/*
 * default_rules.c - Implements default rules
 *
 * Copyright (C) 2019 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <json-c/json.h>
#include <libubox/uloop.h>
#include <libubox/utils.h>
#include <libubus.h>
#include <uci.h>

#include "utils.h"
#include "debug.h"
#include "steer_rules.h"
#include "config.h"
#include "comm.h"
#include "agent.h"

#include "default_steer.h"

steer_verdict_t check_rssi(struct steer_rule *rule, struct sta *sta,
					struct pref_neighbor **nbr)
{
	struct steer_param_rssi *r = (struct steer_param_rssi *)rule->priv;
	steer_verdict_t ret = STEER_SKIP;
	struct pref_neighbor *pref_nbr;
	bool found = false;

	*nbr = NULL;
	trace("Rule[RSSI]: " MACFMT " rssi = %d\n", MAC2STR(sta->macaddr), sta->rssi[0]);

	if (sta->rssi[0] <= (r->low + r->margin)) {
		if (sta->steer_ready < r->H) {
			sta->steer_ready++;
			dbg("Rule[RSSI]: Skip steering. Rssi not low for %d times\n",
					r->H);
			return STEER_SKIP;
		}
	} else {
		if (sta->steer_ready > 0)
			sta->steer_ready--;

		dbg("Rule[RSSI]: STA's rssi not below threshold %d dBm\n",
				r->low);
		return STEER_SKIP;
	}

	if (list_empty(&sta->pref_nbrlist) && sta->wait_for_cntlr_nbr) {
		trace("Rule[RSSI]: skip steering as no preferred neighbor yet"
			"(cntlr_nbrs = %d)\n", !sta->wait_for_cntlr_nbr);
		return STEER_SKIP;
	}

	/* fprintf(stderr, "sta bcnreport = %d   wait_for_cntlr = %d\n",
			sta->supports_bcnreport, sta->wait_for_cntlr_nbr); */

	if (!sta->supports_bcnreport && sta->wait_for_cntlr_nbr) {
		return STEER_SKIP;
	}

	dbg_list_print("STA PrefList", &sta->pref_nbrlist,
			struct pref_neighbor, list, bssid);
	/* If preferred nbr from cntlr is available, then give preference.
	 * Else, when sta supports Beacon report, then pref_nbrlist should
	 * contain most updated nbr from bcnreport.
	 */
	list_for_each_entry(pref_nbr, &sta->pref_nbrlist, list) {
		trace("%s: with neighbor [bssid = " MACFMT "]\n", __func__,
					MAC2STR(pref_nbr->bssid));
		if (!(pref_nbr->flags & NBR_FLAG_CNTLR_APPROVED)) {
			trace("SKip neighbor " MACFMT " - NOT Cntlr approved!\n",
					MAC2STR(pref_nbr->bssid));
			continue;
		}

		if (sta->cntlr_preflist)
			loud("Cntlr PrefList: " MACFMT "\n",
					MAC2STR(sta->cntlr_preflist->bsss));

		if (!sta->wait_for_cntlr_nbr && sta->cntlr_preflist &&
			!memcmp(pref_nbr->bssid, sta->cntlr_preflist->bsss, 6)) {

			found = true;
			break;
		} else if (!sta->cntlr_preflist) {
			dbg("Rule[RSSI]: Cntlr preferred list is empty.\n");
		}

		if (sta->supports_bcnreport) {
			found = true;
			break;
		}
	}

	dbg("Rule[RSSI]: preferred neighbor %s found\n", found ? "" : "NOT");
	if (!found)
		return STEER_SKIP;

	if (pref_nbr->rssi - sta->rssi[0] < r->diffsnr) {
		dbg("Rule[RSSI]: No neighbor with %d dB better RSSI\n", r->diffsnr);
		return STEER_SKIP;
	}

	*nbr = pref_nbr;
	dbg("Rule[RSSI]: Verdict: Steer STA " MACFMT " ====> " MACFMT "\n",
			MAC2STR(sta->macaddr), MAC2STR(pref_nbr->bssid));

	return STEER_OK;
}

steer_verdict_t check_bssload(struct steer_rule *rule, struct sta *sta,
					struct pref_neighbor **nbr)
{
	struct steer_param_bssload *l = (struct steer_param_bssload *)rule->priv;
	steer_verdict_t ret = STEER_SKIP;
	struct netif_fh *netif = sta->vif;
	struct pref_neighbor *pref_nbr;
	float tx_per = 0.0, rx_per = 0.0;
	struct wifi_sta_ext {
		struct wifi_sta sta_info;
		uint32_t ext[8];
	} __attribute__((packed)) sx;
	int steer_factor = 0;
	bool found = false;
#define NBR_LOAD_DIFF_30	30  /* percentage */
#define STA_LOW_THPUT		3   /* Mbps */

	*nbr = NULL;
	/* trace("Rule[BSSLOAD]: BSS-ifname = %s   bssload = %d\n",
			netif->name, netif->bssload); */

	if (list_empty(&sta->pref_nbrlist)) {
		/* trace("Rule[BSSLOAD] skipped as no neighbor APs\n"); */
		return STEER_SKIP;
	}

	if (netif->bssload < l->high)
		return STEER_SKIP;

	/* pref_nbr = list_first_entry(&sta->pref_nbrlist_bssload, struct pref_neighbor, list); */
	list_for_each_entry(pref_nbr, &sta->pref_nbrlist, list) {
		if (netif->bssload - pref_nbr->ch_util >= NBR_LOAD_DIFF_30) {
			found = true;
			break;
		}
	}

	if (!found) {
		dbg("Rule[BSSLOAD]: No neighbor with 30-percent lower loading\n");
		return STEER_SKIP;
	}

	*nbr = pref_nbr;

	/* So, one or more STAs must be steered for load balancing.
	 * NOTE: It can sometimes be contentious to decide which STA to
	 * pick as the victim unless there is a clear configured policy.
	 *
	 * We can use the following to decide the victim STA -
	 *	Not in PS mode
	 *      Low throughput requirement
	 *      Having high tx/rx PER
	 *
	 * based on weighted sum of the factors.
	 * TODO: improve this algo.
	 */
	memset(&sx, 0, sizeof(sx));
	if (!wifi_get_sta_info(netif->name, sta->macaddr, (struct wifi_sta *)&sx)) {
		/* TODO
		if (sx.sta_info.tx_thput < STA_LOW_THPUT)
			steer_factor += 2;
		if (sx.sta_info.rx_thput < STA_LOW_THPUT)
			steer_factor += 2;
		*/
	}

	/* sta's tx/rx_PER is within a limit */
	if (sta->tx_pkts)
		tx_per = 100.0 *
			(float)sta->tx_fail_pkts / (float)(sta->tx_fail_pkts + sta->tx_pkts);

	if (sta->rx_pkts)
		rx_per = 100.0 *
			(float)sta->rx_fail_pkts / (float)(sta->rx_fail_pkts + sta->rx_pkts);

	if (tx_per < 5.0)
		steer_factor -= 1;

	if (rx_per < 5.0)
		steer_factor -= 1;

	if (steer_factor > 0)
		dbg("Rule[BSSLOAD]: Steer sta " MACFMT "\n", MAC2STR(sta->macaddr));

	return steer_factor > 0 ? STEER_OK : STEER_SKIP;
}

void config_rssi(struct steer_rule *rule, void *config, void *c_ctx)
{
	struct steer_param_rssi *r = (struct steer_param_rssi *)rule->priv;
	/* struct agent_config *cfg = (struct agent_config *)config; */
	struct uci_section *s = (struct uci_section *)c_ctx;
	struct uci_element *x;
	struct uci_option *op;

	UNUSED(config);

	uci_foreach_element(&s->options, x) {
		op = uci_to_option(x);
		if (!strncmp(x->name, "rssi_threshold", 14) &&
				op->type == UCI_TYPE_STRING) {
			r->low = atoi(op->v.string);
			dbg("steer config rssi = %d\n", r->low);
		} else if (!strncmp(x->name, "margin", 6) &&
				op->type == UCI_TYPE_STRING) {
			r->margin = atoi(op->v.string);
			dbg("steer config margin = %d\n", r->margin);
		} else if (!strncmp(x->name, "hysteresis", 10) &&
				op->type == UCI_TYPE_STRING) {
			r->H = atoi(op->v.string);
			dbg("steer config hysteresis = %d\n", r->H);
		} else if (!strncmp(x->name, "diffsnr", 7) &&
				op->type == UCI_TYPE_STRING) {
			r->diffsnr = atoi(op->v.string);
			dbg("steer config diffsnr = %d\n", r->diffsnr);
		}
	}
}

void config_bssload(struct steer_rule *rule, void *config, void *c_ctx)
{
	struct steer_param_bssload *l = (struct steer_param_bssload *)rule->priv;
	struct uci_section *s = (struct uci_section *)c_ctx;
	struct uci_element *x;
	struct uci_option *op;

	UNUSED(config);

	uci_foreach_element(&s->options, x) {
		op = uci_to_option(x);
		if (!strncmp(x->name, "bssload_threshold", 17) &&
				op->type == UCI_TYPE_STRING) {
			l->high = atoi(op->v.string);
			dbg("steer config bssload = %d\n", l->high);
		}
	}
}

void init_config_rssi(struct steer_rule *rule, void **cfg)
{
	struct steer_param_rssi *r;

	r = calloc(1, sizeof(struct steer_param_rssi));
	if (r) {
		rule->priv = r;
		r->low = RSSI_LOW_STEER_THRESHOLD;
		r->H = RSSI_HYSTERESIS;
		r->diffsnr = NBR_SNR_DIFF_8DB;
		r->margin = RSSI_LOW_MARGIN;
		*cfg = r;
		dbg("steer init config rssi = %d\n", r->low);
	}
}

void init_config_bssload(struct steer_rule *rule, void **cfg)
{
	struct steer_param_bssload *l;

	l = calloc(1, sizeof(struct steer_param_bssload));
	if (l) {
		rule->priv = l;
		l->high = BSSLOAD_HIGH_STEER_THRESHOLD;
		*cfg = l;
		dbg("steer init config bssload = %d\n", l->high);
	}
}

struct steer_rule rssi = {
	.name = "rssi",
	.check = check_rssi,
	.config = config_rssi,
	.init_config = init_config_rssi,
};

struct steer_rule bssload = {
	.name = "bssload",
	.check = check_bssload,
	.config = config_bssload,
	.init_config = init_config_bssload,
};

register_steer_rule(rssi);
register_steer_rule(bssload);
