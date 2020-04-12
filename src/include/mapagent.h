/*
 * mapagent.h
 * MAP agent's header file including APIs and data structs.
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#ifndef MAPAGENT_H
#define MAPAGENT_H


#define WIFI_DEVICE_MAX_NUM	4
#define WIFI_IFACE_MAX_NUM	16

struct wifi_netdev {
	char radio[16];
	struct {
		char name[16];
		int mode;
	} iface[WIFI_IFACE_MAX_NUM];
};

enum {
	WIFI_IFACE_FH,
	WIFI_IFACE_BK,
};

extern int agent_get_wifi_interfaces(struct wifi_netdev *wifi);


#endif /* MAPAGENT_H */
