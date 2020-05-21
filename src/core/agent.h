/*
 * agent.h - wifiagent header
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#ifndef AGENT_H
#define AGENT_H

#include <easy/easy.h>
#include <wifi.h>

/* defined in agent/main.c */
extern const char *ubus_socket;
extern const char *pidfile;

/** TODO - refine - preferred neighbor candiate for a STA */
struct pref_neighbor {
	uint8_t bssid[6];
	int8_t rssi;
	int8_t rsni;
	uint32_t bssid_info;
	uint8_t reg;
	uint8_t channel;
	uint8_t phy;
	struct list_head list;
	/* to calculate preference */
	uint32_t max_bwrate;	/* max possible downlink phy rate */
	uint32_t est_bwrate;	/* estimated downlink phy rate */
	uint32_t ch_util;	/* channel utilization percent */
	int num_stas;           /* number of stas connected */
	uint32_t flags;         /* struct neighbor flags */
};

struct sta_neighbor {
	struct sta_nbr nbr;
	struct timespec tsp;
	struct list_head list;
};

#define STA_PERIODIC_RUN_INTERVAL       1000       /** 1 sec */
#define STA_NBR_REFRESH_CNT             120        /** x5 = 10 mins in auto */
#define STA_NBR_LIST_INTERVAL           2000  /** fetch bcn rpt after 2 secs of requesting*/
#define STA_NBR_AGEOUT_INTERVAL         10000   /** sta bcnreport is dynamic; expires quickly */

typedef struct cntlr_preflist {
	int num;
	unsigned char bsss[];
} cntlr_preflist_t;

enum sta_steer_policy {
	STA_STEER_ALLOWED  = 1 << 0,    /** steer allowed by agent (default set) */
	STA_STEER_MANDATE  = 1 << 1,    /** steer immediately as instructed by cntlr */
	STA_STEER_OPPORTUNITY = 1 << 2, /** steer at the next opportunity within a time-window */
};

#define sta_steer_allowed(p)	!!((p) & STA_STEER_ALLOWED)

struct sta {
	unsigned char macaddr[6];
	uint32_t caps;                  /** capability bitmap */
	int rssi[4];                    /** rssi of last received pkt */
	uint32_t connected_ms;          /** number of msecs connected */
	uint32_t tx_rate;
	uint32_t rx_rate;
	uint64_t tx_bytes;
	uint64_t rx_bytes;
	uint32_t tx_pkts;
	uint32_t rx_pkts;
	uint32_t tx_fail_pkts;
	uint32_t rx_fail_pkts;
	int tx_thput;              /** estimate based on tx-bytes per sec */
	int rx_thput;              /** rx-bytes per sec */
	struct sta_config *cfg;
#define STEER_BTM	0x10
#define STEER_LEGACY	0x20
	int steer_ready;                    /** steer when reached this state */
	uint32_t steer_policy;              /** steer policies, STA_STEER_* */
	int steer_btm_cnt;                  /** num times tried to BTM-steer STA */
	int steer_secs;                     /** num secs STA adjudged as steering candidate */
	struct list_head rulelist;          /** steering rule list */
	uint32_t steer_opportunity_tmo;     /** steer op timeout in msec */
	struct timespec steer_opportunity;  /** steer opportunity time window */
	struct uloop_timeout sta_steer_timer;/** steer opportunity timer */
	struct uloop_timeout sta_finalize_timer; /** for sta cleanup */
	int ref;                            /** ref counting purpose */
	bool legacy_steered;                /** legacy steered */
	int inform_leaving;                 /** flag indicating leaving BSS */
	bool wait_for_cntlr_nbr;            /** awaiting pref nbr from cntlr */
	bool supports_bcnreport;            /** supports 11K beacon reporting */
	struct uloop_timeout sta_timer;     /** periodic run */
	struct uloop_timeout sta_nbr_timer; /** periodic get neighbor list */
	struct list_head sta_nbrlist;       /** neighbor BSSs as seen by this STA */
	struct list_head pref_nbrlist;      /** neighbors arranged by preference */
	cntlr_preflist_t *cntlr_preflist;   /** neighbors preferred by controller */
	int sta_nbr_nr;                     /** number of neighbor BSSs */
	struct list_head list;              /** next STA in the list */
	struct netif_fh *vif;
};

/* enum netif_type { IFTYPE_WIRED, IFTYPE_WIFI, IFTYPE_UNKNOWN }; */

#define BSS_REFRESH_INTERVAL		60000       /** 1 min */

#define NBR_REFRESH_INTERVAL		600000      /** 10 mins */
#define NBR_AGEOUT_INTERVAL		1800000U    /** not dynamic; so 30mins is good */
#define NBR_SCAN_CNT			60          /** 1 hr */

struct neighbor {
	struct nbr nbr;
	struct timespec tsp;
	struct list_head list;
#define NBR_FLAG_CNTLR_APPROVED     0x1
	uint32_t flags;
};

struct restrict_sta_entry {
	uint8_t sta[6];
	char fh_ifname[16];
	struct uloop_timeout restrict_timer;
	struct list_head list;
};

typedef uint32_t wifi_object_t;

#define WIFI_OBJECT_INVALID	((uint32_t)-1)

/* fronthaul wifi (ap) interface */
struct netif_fh {
	char name[16];
	int channel;
	unsigned char bssid[6];
	char ssid[33];
	int bssload;
	struct netif_fhcfg *cfg;
	int nbr_scan;
	struct uloop_timeout rdr_timer; /** radar nop timer */
	struct uloop_timeout nbr_timer; /** refresh neighbor list timer */
	struct uloop_timeout bss_timer; /** refresh own bss timer */
	struct list_head restrict_stalist;  /* list of restrict_sta_entry */
	struct list_head nbrlist;
	int nbr_nr;
	struct list_head list;
	struct list_head stalist;
	wifi_object_t wifi;
	wifi_object_t radio;
	struct agent *agent;
};

/* backhaul wifi (sta) interface */
struct netif_bk {
	char name[16];
	int channel;
	unsigned char bssid[6];
	char ssid[33];
	struct netif_bkcfg *cfg;
	/* enum netif_type iftype; */
	struct list_head list;
	wifi_object_t wifi;
	wifi_object_t radio;
	struct agent *agent;
};

struct agent_msg {
	void *ctx;
	struct CMD_struct msg;
	struct list_head list;
};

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

/** struct agent - wifi agent */
struct agent {
	int debug;
	struct uloop_timeout heartbeat;
	struct list_head fhlist;
	struct list_head bklist;
	struct ubus_context *ubus_ctx;
	struct ubus_event_handler wifi_evh;
	struct ubus_event_handler ieee1905_evh;
	wifi_object_t wifi;
	struct wifi_netdev ifs[WIFI_DEVICE_MAX_NUM];
	struct agent_config cfg;

	/* msg handling from/to remotes */
	struct msg_queue msgqueue;
	struct worker cmd_dispatcher;

	/* plugins */
	struct list_head pluginlist;
};

extern int start_agent(void);
extern void stop_agent(struct agent *a);

extern int wifiagent_steer_sta(struct ubus_context *ctx, char *ifname,
	unsigned char *sta, int bsscnt, unsigned char *bsss, int optime);


extern int wifiagent_assoc_control_sta(char *fh_ifname, unsigned char *sta,
						int enable, int tmo);

extern int wifiagent_process_cmd(struct ubus_context *ctx,
				struct ubus_request_data *req,
				int cmd_id, char *cmd_data, int cmd_len);

extern int wifiagent_process_cmd_async(struct ubus_context *ctx,
					struct ubus_request_data *req,
					int cmd_id, char *cmd_data,
					int cmd_len);

extern int wifiagent_get_status(struct ubus_context *ctx,
					struct ubus_request_data *req);

#ifdef NOTIFY_EVENTS
extern void wifiagent_notify_event(struct agent *a, void *ev_type, void *ev_data);
#else
#define wifiagent_notify_event(a, e, d)
#endif


extern int plugins_load(int argc, char *argv[], struct list_head *plugins);

#endif /* AGENT_H */
