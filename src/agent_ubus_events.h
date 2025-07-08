/*
 * wifi_ubus_events.h - event handling definitions and declarations
 *
 * Copyright (C) 2025 IOPSYS Software Solutions AB. All rights reserved.
 *
 */

#ifndef WIFI_UBUS_EVENTS_H
#define WIFI_UBUS_EVENTS_H

struct ubus_context;
struct ubus_event_handler;
struct blob_attr;

void agent_event_handler(struct ubus_context *ctx,
		struct ubus_event_handler *ev,
		const char *type, struct blob_attr *msg);
void ieee1905_cmdu_event_handler(void *c, struct blob_attr *msg);

#endif /* WIFI_UBUS_EVENTS_H */
