#ifndef BACKHAUL_BLACKLIST_H
#define BACKHAUL_BLACKLIST_H

#include <stdbool.h>
#include <stdint.h>

#include <timer_impl.h>

struct agent;
struct netif_bk;

void backhaul_bssid_clear(struct agent *a, struct netif_bk *bk);
void backhaul_blacklist_clear(struct agent *a);
bool backhaul_blacklist_update(struct agent *a);
bool backhaul_blacklist_update_ifname(struct agent *a, char *ifname);
bool backhaul_blacklist_contains(struct agent *a, struct netif_bk *bk,
				   uint8_t *bssid);
bool backhaul_blacklist_add(struct agent *a, struct netif_bk *bk,
			      uint8_t *bssid);
bool backhaul_blacklist_del(struct agent *a, struct netif_bk *bk,
			      uint8_t *bssid);
bool backhaul_mod_blacklist(struct agent *a, char *port, char *ssid,
			     uint8_t ssidlen, uint8_t *bssid);

void backhaul_blacklist_join_failed(struct agent *a, struct netif_bk *bk,
				    uint8_t *bssid);
void backhaul_blacklist_disconnect(struct netif_bk *bk);
void backhaul_blacklist_disconnect_others(struct agent *a, const char *ifname);
void backhaul_blacklist_join_fail_clear(struct agent *a, struct netif_bk *bk,
					uint8_t *bssid);
void backhaul_blacklist_timer_cb(atimer_t *t);

#endif