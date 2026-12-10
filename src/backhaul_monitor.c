/*
 * backhaul_monitor.c - Backhaul L3 connectivity monitor
 *
 * Copyright (C) 2025 IOPSYS Software Solutions AB. All rights reserved.
 *
 */

#include "backhaul_monitor.h"

#ifdef BACKHAUL_MONITOR

#include <easy/utils.h>	/* ifopstatus_t, used by if_utils.h */
#include <easy/if_utils.h>
#include <arpa/inet.h>
#include <errno.h>
#include <net/if.h>
#include <netinet/in.h>
#include <linux/neighbour.h>	/* NUD_REACHABLE */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <timer_impl.h>
#include <unistd.h>

#include <netlink/netlink.h>
#include <netlink/addr.h>
#include <netlink/cache.h>
#include <netlink/route/neighbour.h>
#include <netlink/route/nexthop.h>
#include <netlink/route/route.h>
#include <libubox/uloop.h>

#include "agent.h"
#include "backhaul.h"
#include "config.h"
#include "utils/debug.h"

#define BH_MON_L3_CHECK_INTERVAL	10000	/* 10s */
#define BH_MON_L3_OK_INTERVAL	(6 * BH_MON_L3_CHECK_INTERVAL)	/* 1 min */
#define BH_MON_L3_BACKOFF_INTERVAL	(30 * BH_MON_L3_CHECK_INTERVAL)	/* 5 min */
#define BH_MON_L3_IDLE_INTERVAL	(3 * BH_MON_L3_CHECK_INTERVAL)	/* 30s */

#define BH_MON_L3_RELOAD_ATTEMPT	2	/* reconnects before reload */
#define BH_MON_L3_RENEW_GRACE	10	/* seconds after a dhcp renew */
#define BH_MON_L3_RECOVER_MAX	(BH_MON_L3_RELOAD_ATTEMPT + 1)

/* A reassoc or reload plus rescan takes ~15s; re-checking at the 10s
 * cadence would judge it mid-flight, so wait longer.
 */
#define BH_MON_L3_RECOVER_SETTLE	20000	/* 20s */

/* keep the attempt count for link changes 60s after our reconnect or reload */
#define BH_MON_L3_OWN_ACTION_WINDOW	60	/* seconds */

static bool bridge_has_ipv4(const char *bridge)
{
	struct ip_address ips[32] = {0};
	int num = 32;
	int i;

	if (if_getaddrs(bridge, ips, &num) || num <= 0)
		return false;

	for (i = 0; i < num; i++) {
		if (ips[i].family == AF_INET)
			return true;
	}

	return false;
}

struct bh_mon_gw_lookup {
	int ifindex;
	struct in_addr gw;
	bool found;
};

/* callback: gateway of the IPv4 default route on the AL bridge */
static void bh_mon_route_cb(struct nl_object *obj, void *arg)
{
	struct bh_mon_gw_lookup *q = arg;
	struct rtnl_route *route = (struct rtnl_route *)obj;
	struct rtnl_nexthop *nh;
	struct nl_addr *dst, *gw;

	if (q->found || rtnl_route_get_family(route) != AF_INET)
		return;

	dst = rtnl_route_get_dst(route);
	if (!dst || nl_addr_get_prefixlen(dst) != 0)	/* default route only */
		return;

	if (rtnl_route_get_nnexthops(route) < 1)
		return;

	nh = rtnl_route_nexthop_n(route, 0);
	if (!nh || rtnl_route_nh_get_ifindex(nh) != q->ifindex)
		return;

	gw = rtnl_route_nh_get_gateway(nh);
	if (!gw || nl_addr_get_len(gw) != sizeof(q->gw.s_addr))
		return;

	memcpy(&q->gw.s_addr, nl_addr_get_binary_addr(gw), sizeof(q->gw.s_addr));
	q->found = (q->gw.s_addr != 0);
}

static bool bh_mon_get_default_gw(const char *bridge, struct in_addr *gw)
{
	struct bh_mon_gw_lookup q = { .ifindex = if_nametoindex(bridge) };
	struct nl_cache *cache = NULL;
	struct nl_sock *sk;

	if (!q.ifindex)
		return false;

	sk = nl_socket_alloc();
	if (!sk)
		return false;

	if (nl_connect(sk, NETLINK_ROUTE) ||
	    rtnl_route_alloc_cache(sk, AF_INET, 0, &cache)) {
		nl_socket_free(sk);
		return false;
	}

	nl_cache_foreach(cache, bh_mon_route_cb, &q);

	nl_cache_free(cache);
	nl_socket_free(sk);

	if (!q.found) {
		agnt_dbg(LOG_BACKHAUL_MONITOR, "%s: no default gw on %s\n",
			 __func__, bridge);
		return false;
	}

	*gw = q.gw;
	return gw->s_addr != 0;
}

/* Fetch the gateway MAC (for the FDB lookup) and its recently-confirmed bit. */
static bool bh_mon_gw_mac(struct nl_cache *cache, const char *bridge,
			  const struct in_addr *gw, uint8_t *mac,
			  bool *reachable)
{
	int ifindex = if_nametoindex(bridge);
	struct rtnl_neigh *neigh;
	struct nl_addr *dst, *ll;
	bool have_mac = false;

	*reachable = false;
	if (!ifindex)
		return false;

	dst = nl_addr_build(AF_INET, &gw->s_addr, sizeof(gw->s_addr));
	if (!dst)
		return false;

	neigh = rtnl_neigh_get(cache, ifindex, dst);
	nl_addr_put(dst);
	if (!neigh)
		return false;

	ll = rtnl_neigh_get_lladdr(neigh);
	if (ll && nl_addr_get_len(ll) == 6) {
		memcpy(mac, nl_addr_get_binary_addr(ll), 6);
		*reachable = !!(rtnl_neigh_get_state(neigh) & NUD_REACHABLE);
		have_mac = true;
	}

	rtnl_neigh_put(neigh);
	return have_mac;
}

#define BH_MON_ICMP_ECHO		8
#define BH_MON_ICMP_ECHOREPLY	0
#define BH_MON_PING_TIMEOUT_MS	1000	/* 1s; multi-hop backhaul headroom */
#define BH_MON_PING_PROBES		2

enum bh_mon_l3_verdict {
	BH_MON_L3_HEALTHY,
	BH_MON_L3_UNHEALTHY,
	BH_MON_L3_PENDING,
};

static bool bh_mon_ping_start(struct agent *a, const char *bridge,
			  const struct in_addr *gw, bool reachable);

static uint16_t bh_mon_icmp_cksum(const void *buf, size_t len)
{
	const uint16_t *p = buf;
	uint32_t sum = 0;

	while (len > 1) {
		sum += *p++;
		len -= 2;
	}
	if (len)
		sum += *(const uint8_t *)p;

	sum = (sum >> 16) + (sum & 0xffff);
	sum += (sum >> 16);
	return (uint16_t)~sum;
}

struct bh_mon_fdb_lookup {
	struct agent *a;
	const uint8_t *mac;
	bool found;
	bool behind_backhaul;
};

/* accept any backhaul port with the gw MAC (FDB port name == bsta ifname). */
static void bh_mon_fdb_cb(struct nl_object *obj, void *arg)
{
	struct bh_mon_fdb_lookup *q = arg;
	struct rtnl_neigh *neigh = (struct rtnl_neigh *)obj;
	char ifname[IFNAMSIZ] = {0};
	struct nl_addr *ll;
	int ifindex;

	if (q->behind_backhaul || rtnl_neigh_get_family(neigh) != AF_BRIDGE)
		return;

	ll = rtnl_neigh_get_lladdr(neigh);
	if (!ll || nl_addr_get_len(ll) != 6 ||
	    memcmp(nl_addr_get_binary_addr(ll), q->mac, 6))
		return;

	ifindex = rtnl_neigh_get_ifindex(neigh);
	if (ifindex <= 0 || !if_indextoname(ifindex, ifname))
		return;

	q->found = true;
	if (agent_is_bsta_ifname_connected(q->a, ifname))
		q->behind_backhaul = true;
}

static bool bh_mon_gw_behind_backhaul(struct agent *a, struct nl_cache *cache,
				  const uint8_t *gwmac)
{
	struct bh_mon_fdb_lookup q = { .a = a, .mac = gwmac };

	nl_cache_foreach(cache, bh_mon_fdb_cb, &q);

	if (!q.found)
		return true;

	return q.behind_backhaul;
}

/* A gateway behind the backhaul is confirmed by an async ping. */
static enum bh_mon_l3_verdict bh_mon_gw_eval_via_backhaul(struct agent *a,
						  const char *bridge,
						  const struct in_addr *gw)
{
	uint8_t gwmac[6] = {0};
	struct nl_cache *cache = NULL;
	struct nl_sock *sk;
	bool reachable = false;
	enum bh_mon_l3_verdict v;

	sk = nl_socket_alloc();
	if (!sk)
		return BH_MON_L3_HEALTHY;

	/* NL_CACHE_AF_ITER to include the AF_BRIDGE FDB, not only L3. */
	if (nl_connect(sk, NETLINK_ROUTE) ||
	    rtnl_neigh_alloc_cache_flags(sk, &cache, NL_CACHE_AF_ITER)) {
		nl_socket_free(sk);
		return BH_MON_L3_HEALTHY;
	}

	if (bh_mon_gw_mac(cache, bridge, gw, gwmac, &reachable) &&
	    !bh_mon_gw_behind_backhaul(a, cache, gwmac)) {
		/* gateway on a LAN/wired port: a foreign or stale lease */
		v = BH_MON_L3_UNHEALTHY;
	} else if (bh_mon_ping_start(a, bridge, gw, reachable)) {
		/* behind backhaul or MAC unresolved: the ping decides */
		v = BH_MON_L3_PENDING;
	} else {
		/* cannot probe: trust a confirmed neigh, else recover */
		v = reachable ? BH_MON_L3_HEALTHY : BH_MON_L3_UNHEALTHY;
	}

	nl_cache_free(cache);
	nl_socket_free(sk);
	return v;
}

static enum bh_mon_l3_verdict bridge_l3_evaluate(struct agent *a)
{
	const char *bridge = a->cfg.al_bridge;
	struct in_addr gw = {0};

	if (!bridge_has_ipv4(bridge))
		return BH_MON_L3_UNHEALTHY;

	/* no gateway: trust the lease rather than tear down the link */
	if (!bh_mon_get_default_gw(bridge, &gw))
		return BH_MON_L3_HEALTHY;

	return bh_mon_gw_eval_via_backhaul(a, bridge, &gw);
}

/* Reassociate the connected bsta alone so the parent sets up one link */
static bool bh_mon_bsta_reconnect(struct agent *a)
{
	struct netif_bk *bk;
	char cmd[64] = {0};

	if (agent_bsta_steer_is_active_all(a))
		return false;

#if (EASYMESH_VERSION >= 6)
	if (a->bstamld)
		return false;
#endif

	bk = dynbh_get_best_connected_bsta(a);
	if (!bk)
		return false;

	agnt_warn(LOG_BACKHAUL_MONITOR, "%s: reconnecting bsta %s\n",
		  __func__, bk->ifname);

	dynbh_bsta_use_link(a, bk->ifname);
	snprintf(cmd, sizeof(cmd), "bsta_reconnect %s", bk->ifname);

	return agent_exec_platform_scripts(cmd) == 0;
}

/* Returns how long to wait before the next check */
static int backhaul_monitor_recover(struct agent *a, int attempt)
{
	a->backhaul_monitor_recover_time = a->uptime;

	if (attempt >= BH_MON_L3_RELOAD_ATTEMPT) {
		agnt_warn(LOG_BACKHAUL_MONITOR,
			  "%s: no L3 on %s after %d attempts, reloading wireless\n",
			  __func__, a->cfg.al_bridge, attempt);
		uci_reload_services("wireless");
		return BH_MON_L3_RECOVER_SETTLE;
	}

	agnt_warn(LOG_BACKHAUL_MONITOR,
		  "%s: no L3 on %s, reconnecting (attempt %d/%d)\n",
		  __func__, a->cfg.al_bridge, attempt + 1,
		  BH_MON_L3_RECOVER_MAX);
	if (bh_mon_bsta_reconnect(a))
		return BH_MON_L3_RECOVER_SETTLE;

	return BH_MON_L3_CHECK_INTERVAL;
}

static void bh_mon_apply_health(struct agent *a, bool healthy)
{
	int settle;

	if (healthy) {
		if (a->backhaul_monitor_retries)
			agnt_info(LOG_BACKHAUL_MONITOR, "%s: L3 restored on %s\n",
				  __func__, a->cfg.al_bridge);
		a->backhaul_monitor_retries = 0;
		timer_set(&a->backhaul_monitor, BH_MON_L3_OK_INTERVAL);
		return;
	}

	if (a->backhaul_monitor_retries >= BH_MON_L3_RECOVER_MAX) {
		agnt_err(LOG_BACKHAUL_MONITOR,
			 "%s: L3 still down on %s after %d attempts, backing off\n",
			 __func__, a->cfg.al_bridge, BH_MON_L3_RECOVER_MAX);
		a->backhaul_monitor_retries = 0;
		timer_set(&a->backhaul_monitor, BH_MON_L3_BACKOFF_INTERVAL);
		return;
	}

	settle = backhaul_monitor_recover(a, a->backhaul_monitor_retries);
	timer_set(&a->backhaul_monitor, settle);
	a->backhaul_monitor_retries++;
}

static void bh_mon_ping_cancel(struct bh_mon_ping_ctx *p)
{
	if (!p || !p->inflight)
		return;

	timer_del(&p->deadline);
	if (p->ufd.registered)
		uloop_fd_delete(&p->ufd);
	if (p->ufd.fd >= 0)
		close(p->ufd.fd);
	p->ufd.fd = -1;
	p->inflight = false;
}

static void bh_mon_ping_finish(struct bh_mon_ping_ctx *p, bool healthy)
{
	if (!p->inflight)
		return;

	bh_mon_ping_cancel(p);
	bh_mon_apply_health(p->a, healthy);
}

/* uloop read handler: resolve healthy on a matching echo reply. A raw ICMP
 * socket sees all inbound ICMP; the deadline covers the no-reply case.
 */
static void bh_mon_ping_read_cb(struct uloop_fd *ufd, unsigned int events)
{
	struct bh_mon_ping_ctx *p =
		container_of(ufd, struct bh_mon_ping_ctx, ufd);
	uint8_t buf[128];
	ssize_t n;

	(void)events;

	while ((n = recv(ufd->fd, buf, sizeof(buf), MSG_DONTWAIT)) > 0) {
		size_t ihl = (buf[0] & 0x0f) * 4;
		uint16_t rid, rseq;

		if ((size_t)n < ihl + 8 || buf[ihl] != BH_MON_ICMP_ECHOREPLY)
			continue;

		memcpy(&rid, buf + ihl + 4, sizeof(rid));
		memcpy(&rseq, buf + ihl + 6, sizeof(rseq));
		rseq = ntohs(rseq);
		if (rid == p->id &&
		    (uint16_t)(rseq - p->seq_base) < BH_MON_PING_PROBES) {
			bh_mon_ping_finish(p, true);
			return;
		}
	}

	if (ufd->error || ufd->eof)
		bh_mon_ping_finish(p, p->reachable);
}

static void bh_mon_ping_deadline_cb(atimer_t *t)
{
	struct bh_mon_ping_ctx *p =
		container_of(t, struct bh_mon_ping_ctx, deadline);

	bh_mon_ping_finish(p, p->reachable);
}

static bool bh_mon_ping_start(struct agent *a, const char *bridge,
			  const struct in_addr *gw, bool reachable)
{
	struct { uint8_t type, code; uint16_t cksum, id, seq; } req = {0};
	struct sockaddr_in dst = { .sin_family = AF_INET, .sin_addr = *gw };
	struct bh_mon_ping_ctx *p = &a->bh_mon_ping;
	static uint16_t seq_next;
	int fd, i;

	if (p->inflight)
		return false;

	fd = socket(AF_INET, SOCK_RAW | SOCK_NONBLOCK, IPPROTO_ICMP);
	if (fd < 0)
		return false;

	if (setsockopt(fd, SOL_SOCKET, SO_BINDTODEVICE,
		       bridge, strlen(bridge) + 1))
		agnt_dbg(LOG_BACKHAUL_MONITOR, "%s: bind to %s failed\n",
			 __func__, bridge);

	p->a = a;
	p->gw = *gw;
	p->id = (uint16_t)(getpid() & 0xffff);
	p->seq_base = seq_next;
	p->reachable = reachable;

	for (i = 0; i < BH_MON_PING_PROBES; i++) {
		req.type = BH_MON_ICMP_ECHO;
		req.code = 0;
		req.id = p->id;
		req.seq = htons(seq_next++);
		req.cksum = 0;
		req.cksum = bh_mon_icmp_cksum(&req, sizeof(req));
		if (sendto(fd, &req, sizeof(req), 0,
			   (struct sockaddr *)&dst, sizeof(dst)) < 0 &&
		    (errno == ENETUNREACH || errno == EHOSTUNREACH)) {
			/* no route: do not arm a probe that only times out */
			close(fd);
			return false;
		}
	}

	p->ufd.fd = fd;
	p->ufd.cb = bh_mon_ping_read_cb;
	p->inflight = true;
	uloop_fd_add(&p->ufd, ULOOP_READ);
	timer_set(&p->deadline, BH_MON_PING_TIMEOUT_MS);
	return true;
}

void agent_backhaul_monitor_cb(atimer_t *t)
{
	struct agent *a = container_of(t, struct agent, backhaul_monitor);

	if (!a->cfg.backhaul_monitor)
		return;

	/* dynbh owns the eth uplink; only guard a wifi bsta. Idle-poll
	 * until one is up.
	 */
	if (agent_is_backhaul_type_eth() || !agent_is_bsta_connected(a)) {
		a->backhaul_monitor_retries = 0;
		timer_set(&a->backhaul_monitor, BH_MON_L3_IDLE_INTERVAL);
		return;
	}

	/* a renew leaves the bridge without an address for a few seconds */
	if (a->uptime - a->dhcp_renew_uptime < BH_MON_L3_RENEW_GRACE) {
		timer_set(&a->backhaul_monitor, BH_MON_L3_CHECK_INTERVAL);
		return;
	}

	switch (bridge_l3_evaluate(a)) {
	case BH_MON_L3_HEALTHY:
		bh_mon_apply_health(a, true);
		break;
	case BH_MON_L3_UNHEALTHY:
		bh_mon_apply_health(a, false);
		break;
	case BH_MON_L3_PENDING:
		/* ping in flight; bh_mon_ping_finish() reschedules */
		break;
	}
}

void agent_backhaul_monitor_init(struct agent *a)
{
	struct bh_mon_ping_ctx *p = &a->bh_mon_ping;

	if (!a->cfg.backhaul_monitor)
		return;

	bh_mon_ping_cancel(p);
	p->ufd.fd = -1;
	timer_init(&p->deadline, bh_mon_ping_deadline_cb);

	a->backhaul_monitor_retries = 0;
	timer_set(&a->backhaul_monitor, BH_MON_L3_IDLE_INTERVAL);

	agnt_info(LOG_BACKHAUL_MONITOR, "%s: L3 monitor enabled on %s\n",
		  __func__, a->cfg.al_bridge);
}

void agent_backhaul_monitor_stop(struct agent *a)
{
	bh_mon_ping_cancel(&a->bh_mon_ping);
	timer_del(&a->backhaul_monitor);
}

void agent_backhaul_monitor_link_changed(struct agent *a)
{
	int remaining;

	if (!a->cfg.backhaul_monitor)
		return;

	if (a->uptime - a->backhaul_monitor_recover_time >
	    BH_MON_L3_OWN_ACTION_WINDOW)
		a->backhaul_monitor_retries = 0;

	remaining = timer_remaining_ms(&a->backhaul_monitor);
	if (remaining < 0 || remaining > BH_MON_L3_RECOVER_SETTLE)
		timer_set(&a->backhaul_monitor, BH_MON_L3_RECOVER_SETTLE);
}

#endif /* BACKHAUL_MONITOR */
