#include "nl.h"

#include <dirent.h>
#include <easy/if_utils.h>
#include <easy/utils.h>
#include <libubox/list.h>
#include <linux/if_bridge.h>
#include <linux/if_link.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <net/if.h>
#include <netlink/msg.h>
#include <netlink/netlink.h>
#include <netlink/route/rtnl.h>
#include <netlink/socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#include "agent.h"
#include "agent_ubus.h"
#include "config.h"
#include "utils/utils.h"
#include "dynbh/dynbh_nl.h"

struct nl_msg;


static bool ts_is_our_vid(struct ts_context *ts, uint16_t vid)
{
	int i;

	for (i = 0; i < ts->num_vids; i++) {
		if (ts->all_vids[i] == vid)
			return true;
	}

	return false;
}

static struct ts_iface *ts_find_iface(struct ts_context *ts,
				      const char *ifname)
{
	int i;

	for (i = 0; i < TS_IFACE_MAX_NUM; i++) {
		if (strncmp(ts->iface_array[i].name, ifname , 16) == 0)
			return &ts->iface_array[i];
	}

	return NULL;
}

static struct ts_iface *ts_configure_iface(struct ts_context *ts,
					   const char *ifname,
					   uint16_t vid)
{
	struct ts_iface *tsif;
	int i;

	for (i = 0; i < TS_IFACE_MAX_NUM; i++) {
		tsif = &ts->iface_array[i];
		if (tsif->name[0] == '\0') {
			strncpy(tsif->name, ifname, IFNAMSIZ - 1);
			ts->check_tags = true;
			break;
		}

		if (strncmp(tsif->name, ifname, IFNAMSIZ) == 0)
			break;
	}

	if (i >= TS_IFACE_MAX_NUM) {
		agnt_warn(LOG_TS, "Number of TS interfaces too small\n");
		return NULL;
	}

	if (tsif->vid != vid) {
		tsif->vid = vid;
		ts->check_tags = true;
	}

	if (vid != 0 && !ts_is_our_vid(ts, tsif->vid)) {
		if (ts->num_vids < MAX_VIDS)
			ts->all_vids[ts->num_vids++] = tsif->vid;
		else
			agnt_warn(LOG_TS, "Too many vids\n");
	}

	return tsif;
}

void ts_read_bridge_vlan(struct ts_context *ts, const char *br_name)
{
	char ifnames[32][16] = {0};
	int n = 32;
	int ret;
	int i;

	if (!br_name || !if_isbridge(br_name))
		return;

	ret = br_get_iflist(br_name, &n, ifnames);
	if (ret)
		return;

	for (i = 0; i < n; i++) {
		struct ts_iface *tsif;
		uint32_t ifindex = 0;

		tsif = ts_find_iface(ts, ifnames[i]);
		if (!tsif)
			continue;

		ifindex = if_nametoindex(ifnames[i]);
		if (ifindex == 0)
			continue;

		tsif->ifi_index = ifindex;
	}
}

static int send_bridge_vlan_info(struct ts_context *ts, int nlmsg_type,
				 struct ifinfomsg *ifi,
				 struct bridge_vlan_info *vinfo, int n)
{
	struct nl_msg *nlmsg;
	struct nlattr *attr;
	int ret = -1;
	int i;

	nlmsg = nlmsg_alloc_simple(nlmsg_type, NLM_F_REQUEST);
	if (!nlmsg)
		return -1;

	nlmsg_append(nlmsg, ifi, sizeof(*ifi), 0);

	attr = nla_nest_start(nlmsg, IFLA_AF_SPEC);
	if (!attr)
		goto err;

	for (i = 0; i < n; i++)
		nla_put(nlmsg, IFLA_BRIDGE_VLAN_INFO, sizeof(vinfo[i]), &vinfo[i]);

	nla_nest_end(nlmsg, attr);

	ret = nl_send_auto_complete(ts->nl_main_sk, nlmsg);

err:
	nlmsg_free(nlmsg);

	return ret < 0 ? ret : 0;
}

/*
Mod: false = dellink
     true = setlink
*/
static void ts_set_mod_vlan(struct ts_context *ts, struct ts_iface *tsif,
			    struct ifinfomsg *ifi, int n_mod,
			    struct bridge_vlan_info *mod_vinfo, bool mod)
{
	uint8_t action = (mod ?  RTM_SETLINK : RTM_DELLINK);

	if (n_mod > 0) {
		int ret;

		ret = send_bridge_vlan_info(ts, action, ifi, mod_vinfo, n_mod);
		if (ret < 0)
			agnt_warn(LOG_TS, "Failed to %s vlan info for %s\n",
			     (mod ? "add" : "del"), tsif->name);
	}
}

void ts_teardown(struct agent *a, struct ts_context *ts)
{
	int i;
	struct ifinfomsg ifi = { .ifi_family = PF_BRIDGE };
	int n_del = 0;
	struct bridge_vlan_info del_vinfo[MAX_VIDS] = {0};
	char *bridge = a->cfg.al_bridge;

	for (i = 0; i < ts->num_vids; i++) {
		if (!ts->all_vids[i])
			continue;

		del_vinfo[n_del++].vid = ts->all_vids[i];
	}

	if (n_del == 0)
		return;

	ts_read_bridge_vlan(ts, bridge);

	for (i = 0; i < TS_IFACE_MAX_NUM; i++) {
		struct ts_iface *tsif = &ts->iface_array[i];

		if (tsif->name[0] == '\0')
			break;

		ifi.ifi_index = tsif->ifi_index;
		if (ifi.ifi_index <= 0) {
			agnt_warn(LOG_TS, "%s: Wrong index %d for %s\n", __func__, tsif->ifi_index, tsif->name);
			continue;
		}

		ts_set_mod_vlan(ts, tsif, &ifi, n_del, del_vinfo, false);
	}
}

static void ts_set_iface_vlan(struct ts_context *ts, struct ts_iface *tsif)
{
	const uint16_t prim_flags = BRIDGE_VLAN_INFO_PVID | BRIDGE_VLAN_INFO_UNTAGGED;
	struct ifinfomsg ifi = { .ifi_family = PF_BRIDGE };
	struct bridge_vlan_info add_vinfo[MAX_VIDS] = {0};
	struct bridge_vlan_info del_vinfo[MAX_VIDS] = {0};
	int n_del, n_add;
	int ret;

	ifi.ifi_index = tsif->ifi_index;
	if (ifi.ifi_index <= 0) {
		agnt_warn(LOG_TS, "Wrong index %d for %s\n", tsif->ifi_index, tsif->name);
		return;
	}

	n_del = 0;
	n_add = 0;

	agnt_dbg(LOG_TS, "%s: ifname:%s type:%s vid:%d primary:%d\n", __func__,
	    tsif->name, tsif->vid ? "fronthaul" : "backhaul",
	    tsif->vid, ts->primary_vid);

	if (tsif->vid) {
		/* APs - fronthaul/backhaul bss */

		add_vinfo[n_add].vid = tsif->vid;
		add_vinfo[n_add].flags = prim_flags;
		n_add++;

		/* Add additional primary vid untagged */
		if (tsif->vid != ts->primary_vid && ts->primary_vid) {
			del_vinfo[n_del].vid = ts->primary_vid;
			del_vinfo[n_del].flags = 0;
			n_del++;
		}
	} else {
		int i;

		/* APVLAN (wdsX.X.X or wlanX.staY) and backhaul STA - trunk between bridges/devices */
		for (i = 0; i < ts->num_vids; i++) {
			add_vinfo[i].vid = ts->all_vids[i];
			add_vinfo[i].flags = 0;
		}
		n_add = i;
	}

	if (n_add == 0)
		return;

	agnt_dbg(LOG_TS, "add %d del %d vids for %s iface %s %d\n", n_add, n_del,
	    tsif->vid ? "fronthaul" : "backhaul", tsif->name, tsif->ifi_index);

	/* BRIDGE_VLAN_FILTERING will come up with VID 1 as default primary
	 * if it is not used as pvid, get rid of it.
	 */
	if (ts->primary_vid > 1) {
		del_vinfo[n_del++].vid = (uint16_t )1;
	}

	if (n_del > 0) {
		ret = send_bridge_vlan_info(ts, RTM_DELLINK, &ifi, del_vinfo, n_del);
		if (ret < 0)
			agnt_warn(LOG_TS, "Failed to remove vlan info %s\n", tsif->name);
	}

	if (n_add > 0) {
		ret = send_bridge_vlan_info(ts, RTM_SETLINK, &ifi, add_vinfo, n_add);
		if (ret < 0)
			agnt_warn(LOG_TS, "Failed to add vlan info for %s\n", tsif->name);
	}
}

static void ts_set_system(struct ts_context *ts)
{
	char buf[16] = {0};
	char cmd[128] = {0};
	int i;

	if (ts->primary_vid == 0)
		return;

	strncpy(cmd, "/lib/wifi/multiap ts keep", sizeof(cmd) - 1);

	for (i = 0; i < ts->num_vids; i++) {
		uint16_t vid;

		vid = ts->all_vids[i];
		agnt_warn(LOG_TS, "/lib/wifi/multiap ts create %u\n",vid);
		Cmd(buf, sizeof(buf), "/lib/wifi/multiap ts create %u", vid);
		snprintf(cmd + strlen(cmd),  sizeof(cmd) - strlen(cmd), " %hu", vid);
	}

	/* remove any stale vids from network config */
	if (ts->num_vids)
		Cmd(buf, sizeof(buf), cmd);

	agnt_warn(LOG_TS, "/lib/wifi/multiap ts reload\n");
	Cmd(buf, sizeof(buf), "/lib/wifi/multiap ts reload");
}

static void ts_check_ifi(struct agent *a, struct ifinfomsg *ifi, const char *ifname)
{
	struct ts_context *ts = &a->ts;
	struct ts_iface *tsif;

	if (ts->primary_vid == 0)
		return;

/*
	if (ifi->ifi_family == AF_BRIDGE)
		return;
*/

	if (!(ifi->ifi_flags & IFF_UP))
		return;

	tsif = ts_find_iface(ts, ifname);
	if (tsif) {
		ts->check_tags = true;
		agnt_dbg(LOG_TS, "found %s tsif %p ifi_index %d\n", ifname, tsif, tsif->ifi_index);
		return;
	}

	if (!strstr(ifname, "wds") && !strstr(ifname, "sta") &&
	    agent_get_wds_by_ifname(a, ifname) == NULL)
		return;

	tsif = ts_configure_iface(ts, ifname, 0);
	if (tsif) {
		tsif->ifi_index = ifi->ifi_index;
		ts->check_tags = true;
		agnt_dbg(LOG_TS, "added %s tsif %p ifi_index %d\n", ifname, tsif, tsif->ifi_index);
	} else {
		agnt_warn(LOG_TS, "Fail to add %s interface to ts array\n", ifname);
	}
}

int if_updown(const char *ifname, bool up)
{
	int fd;
	struct ifreq ifr;
	short flags;

	if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
		return -1;
	}

	memset(&ifr, 0, sizeof(ifr));
	strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);

	if (ioctl(fd, SIOCGIFFLAGS, &ifr) != 0) {
		close(fd);
		return -1;
	}

	flags = ifr.ifr_flags;

	if (up && !(flags & IFF_UP))
		ifr.ifr_flags |= IFF_UP;

	if (!up && (flags & IFF_UP))
		ifr.ifr_flags &= ~IFF_UP;

	if ((flags != ifr.ifr_flags) && (0 != ioctl(fd, SIOCSIFFLAGS, &ifr))) {
		close(fd);
		return -1;
	}

	close(fd);
	return 0;
}

int nl_wds_checkadd_to_bridge(struct agent *a, const char *ifname, bool up)
{
	const char *bridge = a->cfg.al_bridge;
	int ret;

	if (if_isbridge_interface(ifname)) {
		int i, num, max = 32;
		char if_list[max][16];

		if (br_get_iflist(bridge, &num, if_list)) {
			agnt_dbg(LOG_TS, "Failed to check bridge affiliation\n");
			return -1;
		}

		max = (num < max) ? num : max;
		for (i = 0; i < max; i++) {
			if (!strncmp(ifname, if_list[i], 15)) {
				agnt_dbg(LOG_TS, "Interface %s is already a part of bridge\n",
					   ifname);

				if (up) {
					ret = if_updown(ifname, true);
					if (!ret)
						agnt_dbg(LOG_TS, "%s: Successfully brought up interface %s\n",
							   __func__, ifname);
				}

				return 0;
			}
		}
	}

	agnt_dbg(LOG_TS, "Adding interface %s to bridge %s!\n", ifname, bridge);

	/* add wds iface to bridge */
	ret = br_addif(bridge, ifname);
	if (!ret)
		agnt_dbg(LOG_TS, "Successfully added interface %s to bridge %s\n",
			   ifname, bridge);

	/* bring up wds interface */
	if (up) {
		ret = if_updown(ifname, true);
		if (!ret)
			agnt_dbg(LOG_TS, "%s: Successfully brought up interface %s\n",
				   __func__, ifname);
	}

	return 0;
}

int nl_wds_start_all(struct agent *a)
{
	DIR *dir;
	struct dirent *entry;
	char path[512] = { 0 };

	snprintf(path, 512, "/sys/class/net");

	if (!a->cfg.brcm_setup)
		return 0;

	dir = opendir(path);
	if (dir) {
		while ((entry = readdir(dir)) != NULL) {
			char *ifname = entry->d_name;

			if (!strstr(ifname, "wds"))
				continue;

			nl_wds_checkadd_to_bridge(a, ifname, true);
		}
		closedir(dir);
	}

	return 0;
}

int nl_main_cb(struct nl_msg *msg, void *arg)
{
	struct nlmsghdr *nlh = nlmsg_hdr(msg);
	struct agent *a = (struct agent *) arg;

	a->ts.check_tags = false;

	switch (nlh->nlmsg_type) {
	case RTM_NEWLINK:
#ifdef DYNBH
		dynbh_handle_nlevents_link(a, nlh, true);
#endif
	case RTM_GETLINK:
	{
		struct ifinfomsg *ifi;
		char ifname[16] = {0};

		ifi = NLMSG_DATA(nlh);

		if (if_indextoname(ifi->ifi_index, ifname) == NULL)
			break;

		fprintf(stderr, "ifname = %s  ifindex = %d family = %u status = %s  action = %s\n",
			ifname,
			ifi->ifi_index,
			ifi->ifi_family,
			!!(ifi->ifi_flags & IFF_UP) ? "up" : "down",
			nlh->nlmsg_type == RTM_GETLINK ? "RTM_GETLINK" :
			nlh->nlmsg_type == RTM_NEWLINK ? "RTM_NEWLINK" :
			"RTM_DELLINK");

/*
		if (!(ifi->ifi_flags & IFF_UP))
			break;
*/
		ts_check_ifi(a, ifi, ifname);

		if (!a->cfg.brcm_setup)
			break;

		if (strstr(ifname, "wds"))
			nl_wds_checkadd_to_bridge(a, ifname, !(ifi->ifi_flags & IFF_UP));
		else if (!strncmp(ifname, a->cfg.al_bridge, IFNAMSIZ))
			nl_wds_start_all(a);

		break;
	}
	default:
		break;

	}

	nl_check_vlan(a, false);
	return 0;
}

/* ieee1905 reports the parent AP of each 4addr station interface */
static void ts_parse_i1905_wds(struct ubus_request *req, int type,
			       struct blob_attr *msg)
{
	static const struct blobmsg_policy info_attr[] = {
		[0] = { .name = "interface", .type = BLOBMSG_TYPE_ARRAY },
	};
	static const struct blobmsg_policy iface_attr[] = {
		[0] = { .name = "ifname", .type = BLOBMSG_TYPE_STRING },
		[1] = { .name = "parent_ifname", .type = BLOBMSG_TYPE_STRING },
	};
	struct agent *a = (struct agent *)req->priv;
	struct blob_attr *tb[ARRAY_SIZE(info_attr)];
	struct blob_attr *cur;
	int rem;

	blobmsg_parse(info_attr, ARRAY_SIZE(info_attr), tb, blob_data(msg),
		      blob_len(msg));
	if (!tb[0])
		return;

	blobmsg_for_each_attr(cur, tb[0], rem) {
		struct blob_attr *t[ARRAY_SIZE(iface_attr)];
		const char *ifname;
		const char *parent;

		blobmsg_parse(iface_attr, ARRAY_SIZE(iface_attr), t,
			      blobmsg_data(cur), blobmsg_data_len(cur));
		if (!t[0] || !t[1])
			continue;

		ifname = blobmsg_get_string(t[0]);
		parent = blobmsg_get_string(t[1]);
		if (!get_netif_apcfg_by_name(&a->cfg, parent) ||
		    agent_get_wds_by_ifname(a, ifname))
			continue;

		agnt_dbg(LOG_TS, "%s: %s on %s\n", __func__, ifname, parent);
		netif_alloc_wds(a, ifname);
	}
}

/* WDS interfaces created before we listened for WDS-STA-INTERFACE-ADDED */
static void ts_add_existing_wds(struct agent *a)
{
	ubus_call_object(a->ubus_ctx, a->i1905obj_id, "info",
			 ts_parse_i1905_wds, a);
}

void ts_configure_isolation(struct agent *a, bool add)
{
	agnt_trace(LOG_TS, "%s--->Enter\n", __func__);
	struct netif_apcfg *apcfg = NULL;
	struct ts_context *ts = &a->ts;
	bool guest_isolated = false;

	if (add && !a->cfg.brcm_setup)
		ts_add_existing_wds(a);

	list_for_each_entry(apcfg, &a->cfg.aplist, list) {
		uint16_t vid;
		bool isolate = false;
		int band = 0;

		vid = apcfg->vid;
		if (!is_vid_valid(vid) || (ts->primary_vid > 1 && vid == 1))
			vid = ts->primary_vid;

		if (add)
			isolate = (a->cfg.guest_isolation && (vid != 1 && vid != ts->primary_vid));

		if (isolate)
			guest_isolated = true;

		if (a->cfg.brcm_setup) {
			agnt_dbg(LOG_TS, "/lib/wifi/multiap ts isolate_wds_to_ap %s %s wds+\n", (isolate ? "add" : "del"), apcfg->name);
			runCmd("/lib/wifi/multiap ts isolate_wds_to_ap %s %s wds+", (isolate ? "add" : "del"), apcfg->name);
		} else {
			struct netif_wds *wds = NULL;

			list_for_each_entry(wds, &a->wdslist, list) {
				agnt_dbg(LOG_TS, "/lib/wifi/multiap ts isolate_wds_to_ap %s %s %s\n", (isolate ? "add" : "del"), apcfg->name, wds->ifname);
				runCmd("/lib/wifi/multiap ts isolate_wds_to_ap %s %s %s", (isolate ? "add" : "del"), apcfg->name, wds->ifname);
			}
		}

		switch (apcfg->band) {
		case BAND_2:
			band = 2;
			break;
		case BAND_5:
			band = 5;
			break;
		case BAND_6:
			band = 6;
			break;
		default:
			continue;
		}

		agnt_dbg(LOG_TS, "/lib/wifi/multiap ts isolate_ap %s %u %d %d %s\n", (isolate ? "add" : "del"), ts->primary_vid, vid, band, apcfg->name);
		runCmd("/lib/wifi/multiap ts isolate_ap %s %u %d %d %s", (isolate ? "add" : "del"), ts->primary_vid, vid, band, apcfg->name);
	}

	/* Per-WDS port isolation (eth ports + same-WDS rule): managed once per
	 * WDS interface, not once per (AP, WDS) pair, so that primary-VID AP
	 * del calls cannot corrupt rules that belong to guest-VID APs.
	 */
	if (a->cfg.brcm_setup) {
		agnt_dbg(LOG_TS, "/lib/wifi/multiap ts isolate_wds_to_mapports %s wds+\n",
			 (guest_isolated ? "add" : "del"));
		runCmd("/lib/wifi/multiap ts isolate_wds_to_mapports %s wds+",
		       (guest_isolated ? "add" : "del"));
		agnt_dbg(LOG_TS, "/lib/wifi/multiap ts isolate_cross_wds %s wds+ wds+\n",
			 (guest_isolated ? "add" : "del"));
		runCmd("/lib/wifi/multiap ts isolate_cross_wds %s wds+ wds+",
		       (guest_isolated ? "add" : "del"));
	} else {
		struct netif_wds *wds = NULL;

		list_for_each_entry(wds, &a->wdslist, list) {
			struct list_head *pos;

			agnt_dbg(LOG_TS, "/lib/wifi/multiap ts isolate_wds_to_mapports %s %s\n",
				 (guest_isolated ? "add" : "del"), wds->ifname);
			runCmd("/lib/wifi/multiap ts isolate_wds_to_mapports %s %s",
			       (guest_isolated ? "add" : "del"), wds->ifname);

			/* Cross-WDS isolation: prevent traffic between different WDS interfaces */
			/* Start from wds's successor so each pair is visited once */
			for (pos = wds->list.next; pos != &a->wdslist; pos = pos->next) {
				struct netif_wds *peer_wds = list_entry(pos, struct netif_wds, list);

				agnt_dbg(LOG_TS, "/lib/wifi/multiap ts isolate_cross_wds %s %s %s\n",
					 (guest_isolated ? "add" : "del"), wds->ifname, peer_wds->ifname);
				runCmd("/lib/wifi/multiap ts isolate_cross_wds %s %s %s",
				       (guest_isolated ? "add" : "del"), wds->ifname, peer_wds->ifname);
			}
		}
	}
}

static void ts_read_configs(struct agent *a)
{
	agnt_trace(LOG_TS, "%s--->Enter\n", __func__);
	struct netif_bkcfg *bkcfg = NULL;
	struct netif_apcfg *apcfg = NULL;
	struct ts_context *ts = &a->ts;

	ts->primary_vid = a->pvid;
	memset(ts->all_vids, 0, sizeof(ts->all_vids));
	ts->num_vids = 0;

	if (is_vid_valid(ts->primary_vid)) {
		char buf[16] = {0};
		snprintf(buf, sizeof(buf), "%u", ts->primary_vid);
		setenv("PRIMARY_VID", buf, ts->primary_vid);
		ts->all_vids[0] = ts->primary_vid;
		ts->num_vids++;
	} else
		unsetenv("PRIMARY_VID");

	/* Fronthaul/Backhaul APs */
	list_for_each_entry(apcfg, &a->cfg.aplist, list) {
		uint16_t vid;

		agnt_dbg(LOG_TS, "%s: FH/BH apcfg name %s multi_ap %d\n",
		    __func__, apcfg->name, apcfg->multi_ap);
		vid = apcfg->vid;

		/* VID 1 is not allowed as guest VID */
		if (!is_vid_valid(vid) || (ts->primary_vid > 1 && vid == 1)) {
			agnt_dbg(LOG_TS, "%s: vid:%d was not valid change to primary_vid:%d\n",
					__func__, vid, ts->primary_vid);
			vid = ts->primary_vid;
		}

		ts_configure_iface(ts, apcfg->name, vid);
	}

	/* Backhaul STAs */
	list_for_each_entry(bkcfg, &a->cfg.bklist, list) {
		struct ts_iface *tsif;

		agnt_dbg(LOG_TS, "BK name %s\n", bkcfg->name);
		tsif = ts_configure_iface(ts, bkcfg->name, 0);
		if (tsif)
			tsif->is_bsta = true;
	}
}

struct nl_sock *nl_init_main_sock(struct agent *a)
{
	struct nl_sock *sk;
	int ret = 0;

	sk = nl_socket_alloc();
	if (!sk)
		return NULL;

	nl_socket_disable_seq_check(sk);
	nl_socket_modify_cb(sk, NL_CB_VALID, NL_CB_CUSTOM, nl_main_cb, a);

	ret = nl_connect(sk, NETLINK_ROUTE);
	if (ret)
		agnt_warn(LOG_TS, "%s: nl_connect failed! ret = %d\n", __func__, ret);

	ret = nl_socket_add_memberships(sk, RTNLGRP_LINK, 0);
	if (ret)
		agnt_warn(LOG_TS, "%s: nl_socket_add_memberships failed! ret = %d\n", __func__, ret);

	nl_rtgen_request(sk, RTM_GETLINK, AF_UNSPEC, NLM_F_DUMP);
	nl_socket_set_nonblocking(sk);

	return sk;
}

void nl_free_main_sock(struct nl_sock *sk)
{
	nl_socket_free(sk);
}

void nl_check_vlan(struct agent *a, bool reconf)
{
	struct ts_context *ts = &a->ts;
	char *bridge = a->cfg.al_bridge;

	/* re-read configuration */
	if (reconf) {
		ts_read_configs(a);

		/* check tags after re-loading config */
		ts->check_tags = true;
	}

	/* re-apply configuration */
	if (ts->check_tags) {
		int i;

		agnt_dbg(LOG_TS, "Reading bridge %s vlan config\n", bridge);
		for (i = 0; i < TS_IFACE_MAX_NUM; i++) {
			int j;

			for (j = 0; j < MAX_VIDS; j++) {
				ts->iface_array[i].cur_vinfo[j].vid = 0;
			}

			ts->iface_array[i].ifi_index = 0;
		}
		ts_read_bridge_vlan(ts, bridge);

		for (i = 0; i < TS_IFACE_MAX_NUM; i++) {
			struct ts_iface *tsif = &ts->iface_array[i];

			if (tsif->name[0] == '\0')
				break;

			agnt_dbg(LOG_TS, "checking vlan settings for %s tsif %p index %d\n",
				tsif->name, tsif, tsif->ifi_index);

			/* Add to the bridge if not added already and if not backhaul sta,
			 * bsta bridging is done by dynamically by other entities.
			 */
			if (ts->iface_array[i].ifi_index <= 0 && !tsif->is_bsta) {
				int ret;

				ret = br_addif(bridge, tsif->name);
				agnt_dbg(LOG_TS, "(re)added %s interface to %s with status %d\n",
					tsif->name, bridge, ret);

				ts->iface_array[i].ifi_index = if_nametoindex(tsif->name);
				agnt_dbg(LOG_TS, "get %s index %d\n", tsif->name, tsif->ifi_index);

			}

			if (ts->iface_array[i].ifi_index <= 0)
				continue;
			ts_set_iface_vlan(ts, &ts->iface_array[i]); /* uses main-socket DEL/SET link */
		}
	}

	/* delete any stale configuration from uci */
	if (reconf)
		ts_set_system(ts);

}


void nl_event_uloop_cb(struct uloop_fd *fd, unsigned int events)
{
	struct ts_context *ts = container_of(fd, struct ts_context, nl_sk);
	int ret;

	ret = nl_recvmsgs_default(ts->nl_main_sk);

	if (ret < 0) {
		agnt_dbg(LOG_TS, "read error ENETDOWN - rearm uloop fd monitor\n");
		uloop_fd_delete(fd);
		uloop_fd_add(fd, ULOOP_READ);
	}
}
