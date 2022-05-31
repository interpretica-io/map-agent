/*
 * wifi_ubus.h - wifimngr ubus interface
 *
 * Copyright (C) 2022 IOPSYS Software Solutions AB. All rights reserved.
 *
 */

#ifndef WIFI_UBUS_H
#define WIFI_UBUS_H

#include "../wifidefs.h"

int wifi_ubus_scan_radio_req(struct ubus_context *ubus_ctx, const char *radio,
			     const char *ssid, int channel, int opclass);
int wifi_ubus_ap_set_state(struct ubus_context *ubus_ctx, const char *name, bool up);

int wifi_ubus_start_cac(struct ubus_context *ubus_ctx, const char *radio, struct wifi_cac_entry *cac_entry);
int wifi_ubus_stop_cac(struct ubus_context *ubus_ctx, const char *radio);
int wifi_ubus_del_neighbor(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *bssid);
int wifi_ubus_add_neighbor(struct ubus_context *ubus_ctx, const char *ifname, struct nbr *nbr);
int wifi_ubus_list_neighbor(struct ubus_context *ubus_ctx, const char *ifname,
			    struct nbr *nbr, int *nbr_num);

int wifi_ubus_opclass_preferences(struct ubus_context *ubus_ctx, const char *radio,
				  struct wifi_opclass_supported_element *opclass,
				  int *num);
int wifi_ubus_radio_status(struct ubus_context *ubus_ctx, const char *radio,
			   struct wifi_radio_status *status);
int wifi_ubus_disconnect_sta(struct ubus_context *ubus_ctx, const char *ifname,
			     uint8_t *macaddr, uint16_t reason);
int wifi_ubus_assoc_control(struct ubus_context *ubus_ctx, const char *ifname,
			    uint8_t *macaddr, int enable);
#define wifi_ubus_restrict_sta wifi_ubus_assoc_control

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

int wifi_ubus_ap_status(struct ubus_context *ubus_ctx, const char *ifname, struct wifi_ap_status *ap_status);
int wifi_ubus_radio_scanresults(struct ubus_context *ubus_ctx, const char *radio,
				struct wifi_bss *bss, int *num);

int wifi_ubus_monitor_add(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *macaddr);
int wifi_ubus_monitor_del(struct ubus_context *ubus_ctx, const char *ifname, uint8_t *macaddr);
int wifi_ubus_monitor_get(struct ubus_context *ubus_ctx, const char *ifname,
			  uint8_t *macaddr, struct wifi_monsta *monsta);

int wifi_ubus_chan_switch(struct ubus_context *ubus_ctx, const char *ifname,
			  int channel, int bandwidth, int count);
int wifi_ubus_ap_assoclist(struct ubus_context *ubus_ctx, const char *ifname,
			   uint8_t *sta, int *num);
int wifi_ubus_request_neighbor(struct ubus_context *ubus_ctx, const char *ifname,
			       struct wifi_request_neighbor_param *param);
#endif /* WIFI_UBUS_H */
