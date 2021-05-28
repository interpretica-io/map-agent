
/*
 * compile:
 *   gcc -I/usr/include/libnl3 -o nl_rtlink nl_rtlink.c -lnl-3 -lnl-route-3
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <net/if.h>
#include <uci.h>
#include <string.h>

#include <netlink/netlink.h>
#include <netlink/socket.h>
#include <netlink/msg.h>

#include <sys/ioctl.h>
#include <net/if.h>

#include <libubox/blobmsg.h>
#include <libubox/blobmsg_json.h>
#include <libubox/uloop.h>
#include <libubox/ustream.h>
#include <libubox/utils.h>
#include <libubus.h>

#include <easy/easy.h>

#define UCI_WIRELESS "wireless"
#define UCI_WLAN_IFACE "wifi-iface"


int if_updown(const char *ifname, bool up)
{
	int fd;
	struct ifreq ifr;
	short flags;

	if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
		return -1;
	}

	memset(&ifr, 0, sizeof(ifr));
	strncpy(ifr.ifr_name, ifname, IFNAMSIZ);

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

static int func(struct nl_msg *msg, void *arg)
{
	struct nlmsghdr *nlh = nlmsg_hdr(msg);

	switch (nlh->nlmsg_type) {
	case RTM_GETLINK:
	case RTM_NEWLINK:
	//case RTM_DELLINK:
		{
			struct ifinfomsg *ifi;
			char ifname[16] = {0};
			char *bridge = (char *) arg;
			int ret;

			ifi = NLMSG_DATA(nlh);

			if_indextoname(ifi->ifi_index, ifname);

			//printf("ifname = %s  ifindex = %d  status = %s\n",
			//	ifname,
			//	ifi->ifi_index,
			//	!!(ifi->ifi_flags & IFF_UP) ? "up" : "down");

			//if (!(ifi->ifi_flags & IFF_UP))
			//	break;

			if (!strstr(ifname, "wds"))
				break;

			if (if_isbridge_interface(ifname)) {
				printf("Interface %s is already a part of a bridge\n", ifname);
				break;
			}

			printf("Adding interface %s to bridge %s!\n", ifname, bridge);

			/* add wds iface to bridge */
			ret = br_addif(bridge, ifname);
			if (!ret)
				printf("Successfully added interface %s to " \
						"bridge %s\n", ifname, bridge);

			/* bring up wds interface */
			//ret = if_setflags(ifname, IFF_UP);
			ret = if_updown(ifname, true);
			if (!ret)
				printf("Successfully brought up interface %s\n",
						ifname);
			runCmd("/etc/init.d/ieee1905 restart");
			break;
		}
	default:
		break;

	}

	return 0;
}

int brcm_nl_loop(void *arg)
{
	struct nl_sock *sk;

	sk = nl_socket_alloc();
	if (!sk)
		return 1;

	nl_socket_disable_seq_check(sk);

	nl_socket_modify_cb(sk, NL_CB_VALID, NL_CB_CUSTOM, func, arg);

	nl_connect(sk, NETLINK_ROUTE);
	nl_socket_add_memberships(sk, RTNLGRP_LINK, 0);
	nl_rtgen_request(sk, RTM_GETLINK, AF_UNSPEC, NLM_F_DUMP);

	for (;;)
		nl_recvmsgs_default(sk);

	return 0;
}
