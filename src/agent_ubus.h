/*
 * agent_ubus.h - wifi agent's ubus object header
 *
 * Copyright (C) 2019 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#ifndef AGENT_UBUS_H
#define AGENT_UBUS_H

/* wifi agent ubus objects */
//extern struct ubus_object wifiagent_object;

int agent_publish_object(struct agent *a, const char *objname);
void agent_remove_object(struct agent *a);
void agent_notify_event(struct agent *a, void *ev_type, void *ev_data);

int wifi_ubus_scan_req(struct agent *agent, const char *radio, const char *ssid);

/* Lower layer iface */
int wifi_ubus_scan_radio_req(struct ubus_context *ubus_ctx, const char *radio, const char *ssid);
int wifi_ubus_ap_set_state(struct ubus_context *ubus_ctx, const char *name, bool up);
int wifi_ubus_opclass_preferences(struct ubus_context *ubus_ctx, const char *radio,
				  struct wifi_opclass_supported_element *opclass,
				  int *num);
int wifi_ubus_start_cac(struct ubus_context *ubus_ctx, const char *radio, struct wifi_cac_entry *cac_entry);
int wifi_ubus_stop_cac(struct ubus_context *ubus_ctx, const char *radio);
int wifi_ubus_del_neighbor(struct ubus_context *ubus_ctx, struct netif_fh *fh, uint8_t *bssid);
int wifi_ubus_add_neighbor(struct ubus_context *ubus_ctx, struct netif_fh *fh, struct nbr *nbr);
int wifi_ubus_assoclist(struct ubus_context *ubus_ctx, struct netif_fh *fh);
int wifi_ubus_radio_status(struct ubus_context *ubus_ctx, const char *radio,
			   struct wifi_radio_element *radio_element);
int _wifi_ubus_radio_scanresults(struct ubus_context *ubus_ctx, const char *radio,
			   struct wifi_radio_element *radio_element);
int wifi_ubus_disconnect_sta(struct ubus_context *ubus_ctx, const char *ifname,
			     uint8_t *macaddr, uint16_t reason);
int wifi_ubus_assoc_control(struct ubus_context *ubus_ctx, const char *ifname,
			    uint8_t *macaddr, int enable);
int wifi_ubus_request_btm(struct ubus_context *ubus_ctx, const char *name, uint8_t *macaddr,
			  uint8_t mode, uint32_t disassoc_tmo, uint32_t bssterm_dur);
int wifi_ubus_request_transition(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *macaddr,
				 uint8_t bss_num, uint8_t *bss, int timeout);
int wifi_ubus_add_vendor_ie(struct ubus_context *ubus_ctx, const char *ifname, int mgmt,
			    char *oui, char *data);
int wifi_ubus_del_vendor_ie(struct ubus_context *ubus_ctx, const char *ifname, int mgmt,
			    char *oui, char *data);
int wifi_ubus_get_4addr(struct ubus_context *ubus_ctx, const char *ifname, bool *enable);
int wifi_ubus_set_4addr(struct ubus_context *ubus_ctx, const char *ifname, bool enable);
int wifi_ubus_ap_status(struct ubus_context *ubus_ctx, const char *ifname, struct wifi_ap *ap);
int wifi_ubus_radio_scanresults(struct ubus_context *ubus_ctx, const char *radio,
				struct wifi_bss *bss, int *num);
#endif /* AGENT_UBUS_H */
