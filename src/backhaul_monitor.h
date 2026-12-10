/*
 * backhaul_monitor.h - Backhaul L3 connectivity monitor header
 *
 * Copyright (C) 2025 IOPSYS Software Solutions AB. All rights reserved.
 *
 */

#ifndef BACKHAUL_MONITOR_H
#define BACKHAUL_MONITOR_H

#ifdef BACKHAUL_MONITOR

#include <netinet/in.h>
#include <stdbool.h>
#include <stdint.h>
#include <libubox/uloop.h>
#include <timer_impl.h>

struct agent;

/* Per-agent async gateway-ping state; driven by uloop, never blocks. */
struct bh_mon_ping_ctx {
	struct agent *a;
	struct uloop_fd ufd;
	atimer_t deadline;
	struct in_addr gw;
	uint16_t id;
	uint16_t seq_base;
	bool reachable;
	bool inflight;
};

void agent_backhaul_monitor_cb(atimer_t *t);
void agent_backhaul_monitor_init(struct agent *a);
void agent_backhaul_monitor_stop(struct agent *a);
void agent_backhaul_monitor_link_changed(struct agent *a);
#endif

#endif /* BACKHAUL_MONITOR_H */
