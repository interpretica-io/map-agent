#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include <netlink/netlink.h>
#include <linux/if_bridge.h>

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <uci.h>
#include <json-c/json.h>
#include <libubox/blobmsg.h>
#include <libubox/blobmsg_json.h>
#include <libubox/uloop.h>
#include <libubox/ustream.h>
#include <libubox/utils.h>
#include <libubus.h>

#if (EASYMESH_VERSION >2)
#include <openssl/err.h>
#include <openssl/bn.h>
#include <openssl/evp.h>
#include <openssl/x509.h>
#include <openssl/ec.h>
#endif

#include <i1905_wsc.h>
#ifdef AGENT_SYNC_DYNAMIC_CNTLR_CONFIG
#include <cntlrsync.h>
#endif
#include <timer_impl.h>
#include <cmdu.h>
#include <cmdu_ackq.h>
#include <1905_tlvs.h>
#include <easymesh.h>
#include <easy/easy.h>
#include <map_module.h>

#include "timer.h"
#include "utils/utils.h"
#include "utils/debug.h"
#include "utils/liblist.h"

#if (EASYMESH_VERSION > 2)
#include "dpp.h"
#endif

#include "config.h"
#include "nl.h"
#include "agent_ubus.h"
#include "backhaul.h"
#include "agent.h"



/* enable all bstas and start scanning
*/
void dynbh_bsta_enable_all(struct agent *a)
{
	if (a->cfg.backhaul_override || agent_bsta_steer_is_active_all(a))
		return;

	agent_exec_platform_scripts("bsta_enable_all");
}

/* disconnect + disable all links except passed ifname
 * enable + reconnect on ifname
 */
void dynbh_bsta_swap_to_link(struct agent *a, char *ifname)
{
	char fmt[64] = {0};

	if (a->cfg.backhaul_override)
		return;

	dbg("|%s:%d| swapping link to bsta:%s override:%d\n",
	    __func__, __LINE__, ifname, a->cfg.backhaul_override);

	snprintf(fmt, sizeof(fmt), "bsta_swap_to_link %s", ifname);
	agent_exec_platform_scripts(fmt);
}

/* disconnect and disable all links except passed ifname */
void dynbh_bsta_use_link(struct agent *a, char *ifname)
{
	char fmt[64] = {0};

	UNUSED(a);

	snprintf(fmt, sizeof(fmt), "bsta_use_link %s", ifname);
	agent_exec_platform_scripts(fmt);
}

void dynbh_bsta_disable_lower_priority(struct agent *a, char *ifname)
{
	char fmt[64] = {0};

	if (a->cfg.backhaul_override || agent_bsta_steer_is_active_all(a))
		return;

	dbg("|%s:%d| disabling lower links than bsta:%s override:%d\n",
	    __func__, __LINE__, ifname, a->cfg.backhaul_override);

	snprintf(fmt, sizeof(fmt), "bsta_disable_lower_priority %s", ifname);
	agent_exec_platform_scripts(fmt);
}

void dynbh_bsta_scan_on_enabled(struct agent *a)
{
	UNUSED(a);

	if (a->cfg.backhaul_override || agent_bsta_steer_is_active_all(a))
		return;

	agent_exec_platform_scripts("bsta_scan_on_enabled");
}

void dynbh_bsta_clear_bssid(struct agent *a, char *ifname)
{
	char fmt[64] = {0};

	UNUSED(a);

	strncpy(fmt, "bsta_clear_bssid", sizeof(fmt) - 1);

	if (ifname) {
		snprintf(fmt + strlen(fmt),
			 sizeof(fmt) - strlen(fmt), " %s",
			 ifname);
	}

	agent_exec_platform_scripts(fmt);
}

void dynbh_bsta_clear_all_bssid(struct agent *a)
{
	dynbh_bsta_clear_bssid(a, NULL);
}

struct netif_bk *dynbh_get_best_connected_bsta(struct agent *a)
{
	struct netif_bk *bk = NULL, *best = NULL;

	list_for_each_entry(bk, &a->bklist, list) {
		dbg("|%s:%d| bsta %s enabled %d connected %d priority %u\n",
		    __func__, __LINE__, bk->ifname, bk->cfg->enabled,
		    bk->connected, bk->cfg->priority);

		if (!bk->cfg->enabled || !bk->connected)
			continue;

		if (!best || bk->cfg->priority < best->cfg->priority)
			best = bk;
	}

	return best;
}

void dynbh_upgrade_backhaul_cb(atimer_t *t)
{
	struct agent *a = container_of(t, struct agent, dynbh_scheduler);
	int timeout = 30; /* 30s default */

	/* Check CAC */
	wifi_bsta_check_cac_done(a);

	if (a->dynbh_attempts == 1)
		timeout = 60 * 4; /* 4 minutes */
	else if (a->dynbh_attempts == 2)
		timeout = 60 * 6; /* 6 minutes */
	else if (a->dynbh_attempts >= 3)
		timeout = 60 * 30; /* 30 minutes */

	if ((agent_has_downstream(a) && !a->dynbh_upgrade_ongoing) ||
	    agent_is_backhaul_type_eth() || a->cfg.backhaul_override) {
		timer_set(&a->dynbh_scheduler,
				  timeout * 1000);
		return;
	}

	if (!a->dynbh_upgrade_ongoing) {
		dynbh_bsta_scan_on_enabled(a);
		a->dynbh_upgrade_ongoing = true;
		a->dynbh_attempts++;

		/* clean BSSIDs of better backhauls to get new connection */
		if (a->dynbh_attempts > 3 && !a->cfg.backhaul_override &&
		    /* do not clear BSSIDs when trying to
		     * reconnect over existing backhaul */
		    timer_remaining_ms(&a->bh_lost_timer) == -1 &&
		    timer_remaining_ms(&a->bh_reconf_timer) == -1) {
			struct netif_bk *bk = NULL;

			list_for_each_entry(bk, &a->bklist, list) {
				if (!bk->cfg->enabled || bk->connected)
					continue;

				dynbh_bsta_clear_bssid(a, bk->ifname);
			}
		}

		timer_set(&a->dynbh_scheduler, 15 * 1000);
		timestamp_update(&a->dynbh_last_start);
	} else {
		struct netif_bk *best;

		/* ensure latest configs and states are loaded prior to finding
		 * best bsta
		 */
		agent_check_bsta_connections(a);

		best = dynbh_get_best_connected_bsta(a);
		if (best)
			dynbh_bsta_use_link(a, best->ifname);

		a->dynbh_upgrade_ongoing = false;

		timer_set(&a->dynbh_scheduler, timeout * 1000);
		timestamp_update(&a->dynbh_last_end);
	}
}


void dynbh_bh_reconf_cb(atimer_t *t)
{
	trace("%s: --->\n", __func__);

	struct agent *a = container_of(t, struct agent, bh_reconf_timer);
	struct agent_config *cfg;
	struct dyn_bh_cfg *c;

	if (!a)
		return;

	cfg = &a->cfg;
	if (!cfg) {
		err("%s:%d - missing configuration!\n", __func__, __LINE__);
		return;
	}

	c = &cfg->dbhcfg;
	if (!c) {
		err("%s:%d - missing dynamic backhaul configuration!\n",
		    __func__, __LINE__);
		return;
	}

	dbg("|%s:%d| backhaul fallback link loss timeout: %d sec\n",
		  __func__, __LINE__, c->bh_reconf_tmo);

	if (agent_is_backhaul_type_eth() && c->bh_reconf_tmo) {
		/* additional time */
		timer_set(&a->bh_reconf_timer, c->bh_reconf_tmo * 1000);
		return;
	}

	dynbh_bsta_clear_all_bssid(a);
	agent_config_reload(a);
}

void dynbh_bh_lost_cb(atimer_t *t)
{
	trace("%s: --->\n", __func__);

	struct agent *a = container_of(t, struct agent, bh_lost_timer);
	struct agent_config *cfg;
	struct dyn_bh_cfg *c;

	if (!a)
		return;

	cfg = &a->cfg;
	if (!cfg) {
		err("%s:%d - missing configuration!\n", __func__, __LINE__);
		return;
	}

	c = &cfg->dbhcfg;
	if (!c) {
		err("%s:%d - missing dynamic backhaul configuration!\n",
		    __func__, __LINE__);
		return;
	}

	dbg("|%s:%d| backhaul link loss timeout: %d sec\n",
		  __func__, __LINE__, c->bh_miss_tmo);

	if (agent_is_backhaul_type_eth() && c->bh_miss_tmo) {
		/* additional time */
		timer_set(&a->bh_lost_timer, c->bh_miss_tmo * 1000);
		return;
	}

#ifdef AGENT_ISLAND_PREVENTION
	if (a->cfg.island_prevention)
		/* Stop beaconing, ignore connect attempts, disassociate STAs */
		agent_schedule_fh_disable(a);
#endif /* AGENT_ISLAND_PREVENTION */

	set_value_by_string("mapagent", "agent", "backhaul_override", "",
			    UCI_TYPE_STRING);
	a->cfg.backhaul_override = 0;

	dynbh_bsta_enable_all(a);

	a->dynbh_attempts = 0;
	if (!a->dynbh_upgrade_ongoing)
		timer_set(&a->dynbh_scheduler, 60 * 1000);

	agent_config_reload(a);
	if (timer_remaining_ms(&a->bh_reconf_timer) == -1)
		timer_set(&a->bh_reconf_timer,
				  (c->bh_reconf_tmo - c->bh_miss_tmo) * 1000);
}

int dynbh_handle_bh_lost(struct agent *a, struct netif_bk *bk)
{
	trace("|%s:%d| detected backhaul link loss bk:%s!\n",
		  __func__, __LINE__, bk->ifname);

	struct agent_config *cfg;
	struct dyn_bh_cfg *c;

	if (!a)
		return -1;


	if (!agent_bsta_steer_is_active_all(a)) {
		char fmt[128] = {0};

		snprintf(fmt, sizeof(fmt), "bsta_scan %s", bk->ifname);
		agent_exec_platform_scripts(fmt);
	}


	cfg = &a->cfg;
	if (!cfg) {
		err("%s:%d - missing configuration!\n", __func__, __LINE__);
		return -1;
	}

	c = &cfg->dbhcfg;
	if (!c) {
		err("%s:%d - missing dynamic backhaul configuration!\n",
		    __func__, __LINE__);
		return -1;
	}

	dbg("|%s:%d| backhaul link loss timeout: %d sec\n",
		  __func__, __LINE__, c->bh_miss_tmo);

	if (c->bh_miss_tmo)
		/* Trigger bh link loss timer */
		timer_set(&a->bh_lost_timer, c->bh_miss_tmo * 1000);

	timestamp_update(&a->disconnect_t);
	return 0;
}

void dynbh_disable_unconnected_bsta_cb(atimer_t *t)
{
	struct agent *a = container_of(t, struct agent, disable_unconnected_bstas_scheduler);
	struct netif_bk *bk, *best = NULL;

	list_for_each_entry(bk, &a->bklist, list) {
		if (!bk->cfg->enabled || !bk->connected)
			continue;

		if (!best || bk->cfg->priority < best->cfg->priority)
			best = bk;
	}

	if (best) {
		dynbh_bsta_use_link(a, best->ifname);
		if (!a->dynbh_upgrade_ongoing)
			timer_set(&a->dynbh_scheduler, 30 * 1000);
	}

	a->dynbh_attempts = 0;
}

void agent_check_bsta_connections(struct agent *a)
{
	struct netif_bk *bk;
	bool connected = false;

	list_for_each_entry(bk, &a->bklist, list)
		ubus_call_object(a, bk->wifi, "status", parse_bk, bk);

	/* reloading is costly - only do it once after all parsing is done */
	agent_config_reload(a);

	list_for_each_entry(bk, &a->bklist, list) {
		agent_manage_bsta(a, bk);
		if (bk->connected)
			connected = true;
	}

	a->connected = connected;
}


void agent_manage_bsta(struct agent *a, struct netif_bk *bk)
{
	bool enabled = false;
	char *ifname = bk->ifname;

	if (agent_is_backhaul_type_eth()) {
		wifi_bsta_disconnect(a, ifname);
		return;
	}

	wifi_get_4addr(ifname, &enabled);
	trace("|%s:%d| %s has got 4addr mode %s\n", __func__, __LINE__,
			ifname, (enabled ? "enabled" : "disabled"));

	if (enabled && bk->connected && bk->cfg->enabled) {
		struct netif_bk *best;

		best = dynbh_get_best_connected_bsta(a);
		if (!best) /* should not be possible */
			return;

		if (!if_isbridge_interface(ifname) &&
		    (bk == best || agent_bsta_steer_is_active(bk))) {
			struct netif_bk *b;

			trace("|%s:%d| Attempting to add interface (%s) "\
					" to the bridge\n", __func__, __LINE__,
					ifname);

			list_for_each_entry(b, &a->bklist, list) {
				if (if_isbridge_interface(b->ifname))
					wifi_mod_bridge(a, b->ifname, "remove");
			}

			wifi_mod_bridge(a, ifname, "add");
		}
	} else {
		if (if_isbridge_interface(ifname)) {
			wifi_mod_bridge(a, ifname, "remove");

			/* Handle bk link loss if this is an active bsta */
			if (bk->cfg->enabled) {
				char ul_ifname[16] = {0};

				dynbh_handle_bh_lost(a, bk);

				if (agent_get_backhaul_ifname(a, ul_ifname)) {
					if (!strncmp(ul_ifname, bk->ifname, IFNAMSIZ))
						agent_exec_platform_scripts("unset_uplink wifi");
				}
			}
		}
	}
}

bool agent_is_bsta_connected(struct agent *a)
{
	struct netif_bk *bk;

	list_for_each_entry(bk, &a->bklist, list) {
		if (bk->connected)
			return true;
	}

	return false;
}

bool agent_is_backhaul_type_eth(void)
{
	struct blob_buf bk = {0};
	char type[8] = {0};
	struct blob_attr *tb[1];
	static const struct blobmsg_policy bk_attr[1] = {
		[0] = { .name = "type", .type = BLOBMSG_TYPE_STRING }
	};

	blob_buf_init(&bk, 0);

	if (!blobmsg_add_json_from_file(&bk, MAP_UPLINK_PATH)) {
		dbg("%s: Failed to parse %s\n", __func__, MAP_UPLINK_PATH);
		goto out;
	}

	blobmsg_parse(bk_attr, 1, tb, blob_data(bk.head), blob_len(bk.head));

	if (!tb[0])
		goto out;

	strncpy(type, blobmsg_data(tb[0]), sizeof(type) - 1);

	blob_buf_free(&bk);
	return !strncmp(type, "eth", 4);
out:
	blob_buf_free(&bk);
	return false;
}

bool agent_has_active_backhaul(struct agent *a)
{
	return (agent_is_bsta_connected(a) || agent_is_backhaul_type_eth());
}

char *agent_get_backhaul_ifname(struct agent *a, char *ifname)
{
	struct blob_buf bk = { 0 };
	struct blob_attr *tb[2];
	static const struct blobmsg_policy bk_attr[2] = {
		[0] = { .name = "ifname", .type = BLOBMSG_TYPE_STRING },
		[1] = { .name = "macaddr", .type = BLOBMSG_TYPE_STRING },
	};

	blob_buf_init(&bk, 0);

	if (!blobmsg_add_json_from_file(&bk, MAP_UPLINK_PATH)) {
		dbg("%s: Failed to parse %s\n", __func__, MAP_UPLINK_PATH);
		goto out;
	}

	blobmsg_parse(bk_attr, 2, tb, blob_data(bk.head), blob_len(bk.head));

	if (!tb[0])
		goto out;

	strncpy(ifname, blobmsg_data(tb[0]), IFNAMSIZ - 1);

	if (tb[1]) {
		uint8_t macaddr[6] = {0};

		if (!hwaddr_aton(blobmsg_data(tb[1]), macaddr))
			goto out;

		/* if backhaul differs from last seen backhaul, move last seen to idx 1 */
		if (memcmp(macaddr, a->backhaul_macaddr[0], 6)) {
			memcpy(a->backhaul_macaddr[1], a->backhaul_macaddr[0], 6);
			timestamp_update(&a->backhaul_change_t);
		}

		memcpy(a->backhaul_macaddr[0], macaddr, 6);
	}

	blob_buf_free(&bk);
	return ifname;
out:
	blob_buf_free(&bk);
	return NULL;
}

void agent_trigger_bsta_sync(atimer_t *t)
{
	struct agent *a = container_of(t, struct agent, onboarding_scheduler);

	UNUSED(a);

	agent_exec_platform_scripts("bsta_to_wireless");
}

void agent_update_active_uplink(struct agent *a, char *ifname)
{
	char ev[512] = {0};

	dbg("%s: called.\n", __func__);

	if (!a)
		return;

	sprintf(ev, /* Flawfinder: ignore */
		"{\"action\":\"set_uplink\""
		",\"type\":\"wifi\""
		",\"ifname\":\"%s\"}",
		ifname);

	trace("cntlrinfo: %s\n", ev);
	agent_notify_event(a, "map.agent", ev);
	runCmd("/lib/wifi/multiap set_uplink wifi %s", ifname);
}


int wifi_bsta_disconnect(struct agent *a, const char *ifname)
{
	return wifi_sta_disconnect_ap(ifname, 0);
}

