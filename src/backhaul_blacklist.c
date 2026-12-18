#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "backhaul_blacklist.h"

#include <easy/timestamp.h>
#include <easy/utils.h>
#include <libubox/list.h>
#include <stdio.h>
#include <string.h>

#include "agent.h"
#include "backhaul.h"
#include "config.h"
#include "utils/debug.h"

void backhaul_bssid_clear(struct agent *a, struct netif_bk *bk)
{
	char fmt[64] = {0};

	strncpy(fmt, "bsta_clear_bssid", sizeof(fmt) - 1);

	if (bk) {
		memset(bk->cfg->bssid, 0, 6);

		snprintf(fmt + strlen(fmt), sizeof(fmt) - strlen(fmt),
			" %s", bk->ifname);
	}

	agent_exec_platform_scripts(fmt);
}

void backhaul_blacklist_clear(struct agent *a)
{
	struct wifi_radio_element *re = NULL;

	list_for_each_entry(re, &a->radiolist, list) {
		struct netif_bk *bk = &re->bk;

		if (!re->has_bsta)
			continue;

		memset(bk->blacklist_bssid, 0, sizeof(bk->blacklist_bssid));
		bk->num_blacklist_bssids = 0;
	}

	agent_exec_platform_scripts("bsta_blacklist_bssid_clear");
}

bool backhaul_blacklist_update_ifname(struct agent *a, char *ifname)
{
	struct wifi_radio_element *re = NULL;

	list_for_each_entry(re, &a->radiolist, list) {
		struct netif_bk *bk = &re->bk;
		char cmd[258] = {0};
		int i;

		if (!re->has_bsta)
			continue;

		if (ifname) {
			/* if ifname is passed, only update that ifname */
			if (strncmp(ifname, bk->ifname, 16))
				continue;
		}

		snprintf(cmd, sizeof(cmd), "bsta_blacklist_bssid_set %s", bk->ifname);
		for (i = 0; i < bk->num_blacklist_bssids; i++) {
			snprintf(cmd + strlen(cmd), sizeof(cmd) - strlen(cmd), /* Flawfinder: ignore */
				 " " MACFMT, MAC2STR(bk->blacklist_bssid[i]));
		}

		agent_exec_platform_scripts(cmd);
	}

	return false;
}

bool backhaul_blacklist_update(struct agent *a) {
	return backhaul_blacklist_update_ifname(a, NULL);
}


bool backhaul_blacklist_contains(struct agent *a, struct netif_bk *bk,
				   uint8_t *bssid)
{
	int i;

	for (i = 0; i < bk->num_blacklist_bssids; i++) {
		if (!memcmp(bssid, bk->blacklist_bssid[i], 6))
			return true;
	}

	return false;
}

/* add bssid to bk blacklist */
bool backhaul_blacklist_add(struct agent *a, struct netif_bk *bk,
			      uint8_t *bssid)
{
	int num = bk->num_blacklist_bssids;

	if (num >= BSTA_BLACKLIST_MAX_NUM)
		return false;

	if (backhaul_blacklist_contains(a, bk, bssid))
		return false;

	memcpy(bk->blacklist_bssid[num], bssid, 6);

	bk->num_blacklist_bssids++;

	return true;
}

/* del bssid from bk blacklist */
bool backhaul_blacklist_del(struct agent *a, struct netif_bk *bk,
			      uint8_t *bssid)
{
	bool rc = false;
	int i;

	if (!backhaul_blacklist_contains(a, bk, bssid))
		return false;

	for (i = 0; i < bk->num_blacklist_bssids; i++) {
		int j;

		if (memcmp(bssid, bk->blacklist_bssid[i], 6))
			continue;

		for (j = i; j < bk->num_blacklist_bssids - 1; j++)
			memcpy(bk->blacklist_bssid[j], bk->blacklist_bssid[(j + 1)], 6);

		bk->num_blacklist_bssids--;
		rc = true;
		break;
	}

	return rc;
}

static struct bsta_join_fail *bsta_join_fail_find(struct netif_bk *bk,
						  const uint8_t *bssid)
{
	int i;

	for (i = 0; i < bk->num_join_fails; i++) {
		if (!memcmp(bk->join_fails[i].bssid, bssid, 6))
			return &bk->join_fails[i];
	}

	return NULL;
}

static struct bsta_join_fail *bsta_join_fail_new(struct netif_bk *bk,
						 const uint8_t *bssid)
{
	struct bsta_join_fail *e;

	if (bk->num_join_fails >= BSTA_JOIN_FAIL_BSSID_MAX)
		return NULL;

	e = &bk->join_fails[bk->num_join_fails++];
	memset(e, 0, sizeof(*e));
	memcpy(e->bssid, bssid, 6);

	return e;
}

static void bsta_join_fail_del(struct netif_bk *bk, struct bsta_join_fail *e)
{
	int idx = e - bk->join_fails;

	bk->num_join_fails--;
	memmove(e, e + 1, (bk->num_join_fails - idx) * sizeof(*e));
}

static bool bsta_join_fail_is_blacklisted(struct netif_bk *bk,
					  const uint8_t *bssid)
{
	struct bsta_join_fail *e = bsta_join_fail_find(bk, bssid);

	return e && e->blacklist_t.tv_sec;
}

static void bsta_join_fail_reset(struct netif_bk *bk, const uint8_t *bssid)
{
	struct bsta_join_fail *e = bsta_join_fail_find(bk, bssid);

	if (e)
		bsta_join_fail_del(bk, e);
}

/* check if ssid matches any bk configuration and add or del from blacklist
 * accordingly */
bool backhaul_mod_blacklist(struct agent *a, char *port, char *ssid,
			     uint8_t ssidlen, uint8_t *bssid)
{
	struct wifi_radio_element *re = NULL;
	char bk_ifname[16] = {0};
	bool downstream = false;
	int rc = false;

	if (!timestamp_expired(&a->eth_connect_t, 5000) ||
	    !timestamp_expired(&a->backhaul_change_t, 5000)) {
		dbg("%s: [bsta blacklist algo] Learning topology, " \
		    "discard topology response from port:%s\n",
		    __func__, port);
		return false;
	}


	if (!agent_get_backhaul_ifname(a, bk_ifname))
		return false;

	if (strlen(port) == 0)
		return false;

	/* backhaul ports are always treated as upstream */
	if (!agent_get_bsta_by_ifname(a, port))
		downstream = !!strncmp(bk_ifname, port, 16);

	list_for_each_entry(re, &a->radiolist, list) {
		struct netif_bk *bk = &re->bk;
		char *bk_ssid;
		uint8_t maxlen = 0;
		bool modified = false;

		if (!bk || !bk->cfg)
			continue;

		bk_ssid = bk->cfg->ssid;

		maxlen = (strlen(bk_ssid) > ssidlen ?
			  strlen(bk_ssid) : ssidlen);

		if (strncmp(ssid, bk_ssid, maxlen))
			continue;

		if (downstream) {
			modified = backhaul_blacklist_add(a, bk, bssid);
			/* a downstream BSSID stays blacklisted: drop the
			 * join-fail record, or its timeout would remove it
			 */
			bsta_join_fail_reset(bk, bssid);
			if (!memcmp(bk->cfg->bssid, bssid, 6))
				backhaul_bssid_clear(a, bk);
		} else if (!bsta_join_fail_is_blacklisted(bk, bssid)) {
			/* failed joins have their own timeout */
			modified = backhaul_blacklist_del(a, bk, bssid);
		}

		rc |= modified;
	}

	if (rc)
		backhaul_blacklist_update(a);

	return rc;
}

static bool bsta_within_ignore_time(const struct timespec *ts)
{
	return ts->tv_sec &&
	       timestamp_elapsed_sec(ts) < BSTA_JOIN_FAIL_IGNORE_TIME;
}

/* the agent disconnects this bsta itself, that is not a failed join */
void backhaul_blacklist_disconnect(struct netif_bk *bk)
{
	timestamp_update(&bk->self_disconnect_t);
}

void backhaul_blacklist_disconnect_others(struct agent *a, const char *ifname)
{
	struct wifi_radio_element *re = NULL;

	list_for_each_entry(re, &a->radiolist, list) {
		if (re->has_bsta && strncmp(re->bk.ifname, ifname, IFNAMSIZ))
			backhaul_blacklist_disconnect(&re->bk);
	}
}

/* not if the agent caused the disconnect, or during WPS or a steer */
static bool bsta_is_join_fail(struct netif_bk *bk, const uint8_t *bssid)
{
	if (hwaddr_is_zero(bssid) || bk->wps_active ||
	    agent_bsta_steer_is_active(bk))
		return false;

	return !bsta_within_ignore_time(&bk->self_disconnect_t) &&
	       !bsta_within_ignore_time(&bk->disconnect_t);
}

static void bsta_join_fail_blacklist(struct agent *a, struct netif_bk *bk,
				     struct bsta_join_fail *e)
{
	/* already ignored for another reason, or no room left */
	if (!backhaul_blacklist_add(a, bk, e->bssid)) {
		bsta_join_fail_del(bk, e);
		return;
	}

	if (bk->cfg && !memcmp(bk->cfg->bssid, e->bssid, 6))
		backhaul_bssid_clear(a, bk);

	backhaul_blacklist_update_ifname(a, bk->ifname);
	timestamp_update(&e->blacklist_t);

	warn("%s: %s: blacklist " MACFMT " for %ds (%u failed joins)\n",
	     __func__, bk->ifname, MAC2STR(e->bssid),
	     BSTA_JOIN_FAIL_BLACKLIST_TIME, e->num_fails);
}

/* count a failed join to bssid, blacklist it after too many */
void backhaul_blacklist_join_failed(struct agent *a, struct netif_bk *bk,
				    uint8_t *bssid)
{
	struct bsta_join_fail *e;

	if (!bsta_is_join_fail(bk, bssid))
		return;

	e = bsta_join_fail_find(bk, bssid);
	if (!e)
		e = bsta_join_fail_new(bk, bssid);
	if (!e || e->blacklist_t.tv_sec)
		return;

	if (bsta_within_ignore_time(&e->last_fail_t))
		return;

	if (e->num_fails &&
	    timestamp_elapsed_sec(&e->first_fail_t) > BSTA_JOIN_FAIL_WINDOW)
		e->num_fails = 0;

	timestamp_update(&e->last_fail_t);
	if (!e->num_fails)
		e->first_fail_t = e->last_fail_t;

	if (++e->num_fails >= BSTA_JOIN_FAIL_MAX)
		bsta_join_fail_blacklist(a, bk, e);
}

void backhaul_blacklist_join_fail_clear(struct agent *a, struct netif_bk *bk,
					uint8_t *bssid)
{
	struct bsta_join_fail *e = bsta_join_fail_find(bk, bssid);
	bool listed;

	if (!e)
		return;

	listed = e->blacklist_t.tv_sec != 0;
	bsta_join_fail_del(bk, e);

	if (listed && backhaul_blacklist_del(a, bk, bssid))
		backhaul_blacklist_update_ifname(a, bk->ifname);
}

static bool bsta_join_fail_expired(struct bsta_join_fail *e)
{
	if (e->blacklist_t.tv_sec)
		return timestamp_elapsed_sec(&e->blacklist_t) >=
		       BSTA_JOIN_FAIL_BLACKLIST_TIME;

	return timestamp_elapsed_sec(&e->first_fail_t) > BSTA_JOIN_FAIL_WINDOW;
}

/* drop expired records, and take their BSSID off the ignore list */
static void bsta_join_fails_expire(struct agent *a, struct netif_bk *bk)
{
	bool changed = false;
	int i;

	for (i = bk->num_join_fails - 1; i >= 0; i--) {
		struct bsta_join_fail *e = &bk->join_fails[i];

		if (!bsta_join_fail_expired(e))
			continue;

		if (e->blacklist_t.tv_sec) {
			changed |= backhaul_blacklist_del(a, bk, e->bssid);
			warn("%s: %s: unblacklist " MACFMT "\n", __func__,
			     bk->ifname, MAC2STR(e->bssid));
		}

		bsta_join_fail_del(bk, e);
	}

	if (changed)
		backhaul_blacklist_update_ifname(a, bk->ifname);
}

void backhaul_blacklist_timer_cb(atimer_t *t)
{
	struct agent *a = container_of(t, struct agent, bh_blacklist_timer);
	struct wifi_radio_element *re = NULL;

	list_for_each_entry(re, &a->radiolist, list) {
		if (re->has_bsta)
			bsta_join_fails_expire(a, &re->bk);
	}

	timer_set(&a->bh_blacklist_timer, BSTA_JOIN_FAIL_CHECK_INTERVAL * 1000);
}
