#ifdef EASYMESH_VENDOR_EXT

#include <stdio.h>
#include <string.h>
#include <cmdu.h>
#include "agent.h"
#include "agent_map.h"
#include "utils/debug.h"
#include "wifi_ubus.h"
#include "vendor.h"


int agent_gen_vendor_specific_probe_req_tlv(struct agent *a,
		struct cmdu_buff *frm, uint8_t *sta_mac, uint8_t *bssid,
		uint8_t rcpi)
{
	struct tlv *t;
	struct tlv_vendor_probe_req *data;
	int ret;
	const uint8_t vendor_oui[4] = {0};

#ifdef EASYMESH_VENDOR_EXT_OUI
	BUF_PUT_BE24(vendor_oui, EASYMESH_VENDOR_EXT_OUI);
#else
	BUF_PUT_BE24(vendor_oui, EASYMESH_VENDOR_EXT_OUI_DEFAULT);
#endif

	/* prepare TLVs */
	t = cmdu_reserve_tlv(frm, 40);
	if (!t) {
		dbg("%s: -ENOMEM\n", __func__);
		return -1;
	}

	t->type = TLV_TYPE_VENDOR_SPECIFIC;
	t->len = sizeof(struct tlv_vendor_probe_req);
	data = (struct tlv_vendor_probe_req *)t->data;

	memcpy(data->vendor_impl.vendor.oui, vendor_oui, 3);
	data->vendor_impl.vendor_type = TLV_VENDOR_TYPE_IMPL_PROBE_REQ;
	memcpy(data->macaddr, sta_mac, 6);
	memcpy(data->bssid, bssid, 6);
	data->rcpi = rcpi;
	ret = cmdu_put_tlv(frm, t);
	if (ret) {
		err("%s: error: cmdu_put_tlv()\n", __func__);
		return -1;
	}

	return 0;
}

struct cmdu_buff *agent_gen_vendor_specific_probe_req(
	struct agent *a,
	uint8_t *sta_mac,
	uint8_t *bssid,
	uint8_t rcpi)
{
	uint16_t mid = 0;
	int ret;
	struct cmdu_buff *frm;

	frm = cmdu_alloc_simple(CMDU_TYPE_VENDOR_SPECIFIC, &mid);
	if (!frm) {
		dbg("%s: -ENOMEM\n", __func__);
		return NULL;
	}

	memcpy(frm->origin, a->cntlr_almac, 6);

	ret = agent_gen_vendor_specific_probe_req_tlv(a, frm, sta_mac, bssid,
		rcpi);
	if (ret != 0)
		goto error;

	cmdu_put_eom(frm);
	return frm;

error:
	cmdu_free(frm);
	return NULL;
}

int handle_vendor_specific_disassociate_sta(void *agent,
		struct tlv_vendor_disassociate_sta *tlv)
{
	struct agent *a = (struct agent *) agent;
	struct netif_ap *ap;
	uint16_t reason = 0;
	struct sta *s;

	s = agent_get_sta(a, tlv->macaddr);
	if (!s) {
		warn("%s: STA ("MACFMT") not found\n", __func__,
			MAC2STR(tlv->macaddr));
		return -1;
	}

	ap = agent_get_ap(a, s->bssid);
	if (!ap) {
		warn("%s: AP ("MACFMT") not found\n", __func__,
			MAC2STR(s->bssid));
		return -1;
	}

	reason = BUF_GET_BE16(tlv->reason);
	wifi_ubus_disconnect_sta(a->ubus_ctx, ap->ifname,
				 tlv->macaddr, reason);
	return 0;
}

void agent_reset_countdown_cb(atimer_t *t)
{
	struct agent *a = container_of(t, struct agent, reset_countdown);

	info("%s: reset countdown expired, resetting the MultiAP stack\n", __func__);

	if (agent_reset_stack(a) != UBUS_STATUS_OK)
		warn("%s: agent_reset_stack() failed\n", __func__);
}

static bool reset_targets_us(struct agent *a, uint8_t num_agent, uint8_t (*agent_alid)[6])
{
	int i;

	/* an empty agent list targets every agent */
	if (!num_agent)
		return true;

	for (i = 0; i < num_agent; i++) {
		if (hwaddr_equal(agent_alid[i], a->almac))
			return true;
	}

	return false;
}

int handle_vendor_specific_reset_prepare(void *agent, struct cmdu_buff *rx_cmdu,
					 struct tlv_vendor_reset_prepare *tlv)
{
	struct agent *a = (struct agent *) agent;
	uint16_t delay;

	if (!reset_targets_us(a, tlv->num_agent, tlv->agent_alid)) {
		dbg("%s: reset prepare not addressed to us, ignoring\n", __func__);
		return 0;
	}

	delay = BUF_GET_BE16(tlv->max_time_before_reset);
	if (!delay) {
		warn("%s: reset prepare with zero delay, ignoring\n", __func__);
		return 0;
	}

	send_1905_acknowledge(a, rx_cmdu->origin, cmdu_get_mid(rx_cmdu), NULL, 0);

	info("%s: reset announced by " MACFMT ", resetting in %us\n",
	     __func__, MAC2STR(rx_cmdu->origin), delay);

	timer_set(&a->reset_countdown, (uint32_t)delay * 1000);

	return 0;
}

int handle_vendor_specific_reset_abort(void *agent,
				       struct tlv_vendor_reset_abort *tlv)
{
	struct agent *a = (struct agent *) agent;

	if (!reset_targets_us(a, tlv->num_agent, tlv->agent_alid)) {
		dbg("%s: reset abort not addressed to us, ignoring\n", __func__);
		return 0;
	}

	if (!timer_pending(&a->reset_countdown)) {
		dbg("%s: no reset pending, ignoring abort\n", __func__);
		return 0;
	}

	info("%s: pending reset aborted\n", __func__);
	timer_del(&a->reset_countdown);

	return 0;
}

int handle_vendor_specific_reload_wifi(void *agent, struct tlv_vendor_reload_wifi *tlv)
{
	trace("%s: --->\n", __func__);

	agent_exec_platform_scripts("wireless_reload");

	trace("%s: Wi-Fi reload triggered\n", __func__);
	return 0;
}

int handle_vendor_extension(void *agent, struct cmdu_buff *rx_cmdu, struct node *n)
{
	struct tlv *tv[1][TLV_MAXNUM] = {0};
	struct tlv_vendor_specific *tlv;
	struct tlv_vendor_impl *tlv_impl;
	const uint8_t vendor_oui[4] = {0};

	if (!map_cmdu_validate_parse(rx_cmdu, tv, ARRAY_SIZE(tv), n->map_profile)) {
		dbg("%s: Invalid Vendor Specific CMDU, err = (%d) '%s'\n", __func__,
		    map_error, map_strerror(map_error));
		return -1;
	}

	tlv = (struct tlv_vendor_specific *)tv[0][0]->data;

#ifdef EASYMESH_VENDOR_EXT_OUI
	BUF_PUT_BE24(vendor_oui, EASYMESH_VENDOR_EXT_OUI);
#else
	BUF_PUT_BE24(vendor_oui, EASYMESH_VENDOR_EXT_OUI_DEFAULT);
#endif

	if (memcmp(vendor_oui, tlv->oui, 3)) {
		warn("%s: unknown vendor TLV\n", __func__);
		return -1;
	}

	if (tv[0][0]->len < sizeof(struct tlv_vendor_impl)) {
		warn("%s: invalid length of vendor TLV\n", __func__);
		return -1;
	}

	tlv_impl = (struct tlv_vendor_impl *)tv[0][0]->data;

	switch (tlv_impl->vendor_type) {
	case TLV_VENDOR_TYPE_IMPL_DISASSOCIATE_STA:
		if (tv[0][0]->len < sizeof(struct tlv_vendor_disassociate_sta)) {
			warn("%s: invalid length of vendor Disassociate STA TLV\n", __func__);
			return -1;
		}
		return handle_vendor_specific_disassociate_sta(agent,
			(struct tlv_vendor_disassociate_sta *)tlv_impl);
	case TLV_VENDOR_TYPE_IMPL_RELOAD_WIFI:
		return handle_vendor_specific_reload_wifi(agent,
				(struct tlv_vendor_reload_wifi *)tlv_impl);
	case TLV_VENDOR_TYPE_IMPL_RESET_PREPARE: {
		struct tlv_vendor_reset_prepare *prepare =
			(struct tlv_vendor_reset_prepare *)tlv_impl;

		/* num_agent may only be read once the base size is known good */
		if (tv[0][0]->len < sizeof(*prepare) ||
		    tv[0][0]->len < sizeof(*prepare) + (prepare->num_agent * 6)) {
			warn("%s: invalid length of vendor Reset Prepare TLV\n", __func__);
			return -1;
		}

		return handle_vendor_specific_reset_prepare(agent, rx_cmdu, prepare);
	}
	case TLV_VENDOR_TYPE_IMPL_RESET_ABORT: {
		struct tlv_vendor_reset_abort *abort =
			(struct tlv_vendor_reset_abort *)tlv_impl;

		/* num_agent may only be read once the base size is known good */
		if (tv[0][0]->len < sizeof(*abort) ||
		    tv[0][0]->len < sizeof(*abort) + (abort->num_agent * 6)) {
			warn("%s: invalid length of vendor Reset Abort TLV\n", __func__);
			return -1;
		}

		return handle_vendor_specific_reset_abort(agent, abort);
	}
	default:
		warn("%s: unknown type of vendor TLV\n", __func__);
		break;
	}

	return -1;
}
#endif
