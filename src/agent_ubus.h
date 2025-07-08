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

struct agent;
struct ubus_object;

int agent_publish_object(struct agent *a, const char *objname);
void agent_remove_object(struct agent *a, struct ubus_object *obj);
void agent_notify_event(struct agent *a, const void *ev_type, void *ev_data);
void agent_notify_iface_event(struct agent *a, void *ev_ifname,
		const char *ev_type, void *ev_data);

#endif /* AGENT_UBUS_H */
