#ifndef DYNBH_H
#define DYNBH_H

struct apconf_search {
	char ifname[16];
	uint8_t num_mid;
	uint16_t mid[32];
	struct uloop_timeout bridge_add;
	struct uloop_timeout send_query;
	struct list_head list;
	struct mapclient_private *ctx;
};

struct ethport {
	char ifname[16];
	bool link_trigger; /*  */

	/* ifindex */
};

struct mapclient_private {
	char alidstr[16]; /* 6 octet macaddr without separators */
	uint16_t cmdu_mask;
	struct ubus_context *ctx;
	uint32_t oid;
	uint32_t map_oid;
	struct ubus_subscriber sub;
	struct ubus_event_handler evh;
	int queued_searches;
	struct list_head searches; /* currently active autoconfig search queries */
	struct list_head loops;
	struct list_head ethportlist; /*  */
};


void delif(char *ifname);
void addif(char *ifname);

struct apconf_search *apconf_by_ifname(struct mapclient_private *p, char *ifname);
struct apconf_search *loop_by_ifname(struct mapclient_private *p, char *ifname);
struct apconf_search *apconf_by_mid(struct mapclient_private *p, uint16_t mid);


void free_apconf_search(struct apconf_search *ap);

#endif