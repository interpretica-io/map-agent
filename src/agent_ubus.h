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
int wifi_ubus_assoclist(struct ubus_context *ubus_ctx, struct netif_fh *fh);
int _wifi_ubus_radio_scanresults(struct ubus_context *ubus_ctx, const char *radio,
			   struct wifi_radio_element *radio_element);
int wifi_ubus_ap_status(struct ubus_context *ubus_ctx, const char *ifname, struct wifi_ap *ap);
int wifi_ubus_radio_scanresults(struct ubus_context *ubus_ctx, const char *radio,
				struct wifi_bss *bss, int *num);
#endif /* AGENT_UBUS_H */
