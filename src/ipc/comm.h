/*
 * comm.h
 * Defines communication interface between controller and agents.
 *
 * Copyright (C) 2019 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: anjan.chanda@iopsys.eu
 *
 */

#ifndef COMM_H
#define COMM_H

#include <stdint.h>

/** Commands from controller to agent(s) */
enum {
	CMD_UNDEFINED = 0,
	CMD_SCAN,
	CMD_STEER_POLICY,
	CMD_STEER_EXCLUDE,
	CMD_STEER_EXCLUDE_DEL,
	CMD_STEER = 5,
	CMD_ASSOC_CONTROL,
	CMD_GET_RADIO_INFO,
	CMD_GET_BSS_INFO,
	CMD_GET_ASSOCLIST,
	CMD_MONITOR_STA = 10,
	CMD_GET_MONITOR_STA,
	CMD_ADD_NEIGHBOR,
	CMD_DEL_NEIGHBOR,
	CMD_CHANNEL_PLAN,
	CMD_GET_SCANRES = 15,
	CMD_SET_PARAM,
	CMD_GET_MOBID,
	CMD_GET_OUI,
	CMD_FLUSH_ARP,
	CMD_DISCONNECT_STA,
	/* .. others as needed */
	CMD_MAX,
};

static char *_CMDSTRING[] = {
	[CMD_UNDEFINED] =		"UNDEFINED",
	[CMD_SCAN] =			"SCAN",
	[CMD_STEER_POLICY] =		"STEER_POLICY",
	[CMD_STEER_EXCLUDE] =		"STEER_EXCLUDE",
	[CMD_STEER_EXCLUDE_DEL] =	"STEER_EXCLUDE_DEL",
	[CMD_STEER] =			"STEER",
	[CMD_ASSOC_CONTROL] =		"ACCESS_CONTROL",
	[CMD_GET_RADIO_INFO] =		"GET_RADIO_INFO",
	[CMD_GET_BSS_INFO] =		"GET_BSS_INFO",
	[CMD_GET_ASSOCLIST] =           "GET_ASSOCLIST",
	[CMD_MONITOR_STA] =		"MONITOR_STA",
	[CMD_GET_MONITOR_STA] =		"GET_MONITOR_STA",
	[CMD_ADD_NEIGHBOR] =		"ADD_NEIGHBOR",
	[CMD_DEL_NEIGHBOR] =		"DEL_NEIGHBOR",
	[CMD_CHANNEL_PLAN] =		"CHANNEL_PLAN",
	[CMD_GET_SCANRES] =		"GET_SCANRES",
	[CMD_SET_PARAM] =		"SET_PARAM",
	[CMD_GET_MOBID] =		"GET_MOBID",
	[CMD_GET_OUI] =			"GET_OUI",
	[CMD_FLUSH_ARP] =		"FLUSH_ARP",
	[CMD_DISCONNECT_STA] =		"CMD_DISCONNECT_STA",
};

static inline char *CMDSTRING(int m)
{
	return (m > 0 && m < CMD_MAX) ? _CMDSTRING[m] : "Undefined";
}

typedef void (*CMD_resp_handler_t)(void *self,
					void *resp_data,
					int resp_len,
					void *cookie);

struct CMD_struct {
	int id;
	int len;
	void *data;
	int timeout;
	CMD_resp_handler_t resp;
	void *self;
	void *cookie;
	void *ipc;
};

struct comm_interface {
	void *priv;
	int (*create)(void **handle);
	int (*destroy)(void *handle);
	int (*send_msg)(void *handle, void *dest, struct CMD_struct *cmd);
	int (*send_msg_async)(void *handle, void *dest, struct CMD_struct *cmd);
};

/* default comm interface */
extern const struct comm_interface comm_iface;

static inline int comm_create(void **handle)
{
	return comm_iface.create(handle);
}

static inline int comm_destroy(void *handle)
{
	return comm_iface.destroy(handle);
}

static inline int comm_send_msg(void *handle, void *dest, struct CMD_struct *cmd)
{
	return comm_iface.send_msg(handle, dest, cmd);
}

static inline int comm_send_msg_async(void *handle, void *dest, struct CMD_struct *cmd)
{
	return comm_iface.send_msg_async(handle, dest, cmd);
}

extern int _comm_cmd(void *comm, void *self, void *dest,
		int cmd, void *data, int len,
		void (*response)(void *self, void *resp, int rlen, void *cookie),
		void *cookie, int is_async);

#define CMD(c,s,t,m,d,l,r,k)		_comm_cmd(c, s, t, m, d, l, r, k, 0)
#define CMD_ASYNC(c,s,t,m,d,l,r,k)	_comm_cmd(c, s, t, m, d, l, r, k, 1)

struct msg {
	void *ctx;
	struct CMD_struct msg;
	struct list_head list;
};

/* shared msg queue */
struct msg_queue {
	struct list_head mq;
	pthread_mutex_t lock;
	pthread_cond_t empty;
};

int mq_init(struct msg_queue *q);
int mq_destroy(struct msg_queue *q);
void mq_flush(struct msg_queue *q);
struct msg *mq_alloc_msg(int sizeof_ipc);
void mq_free_msg(struct msg *m);

#define msg_ipc(__m)	__m->msg.ipc

extern void mq_wait_for_msg(struct msg_queue *q);
extern void mq_signal_msg(struct msg_queue *q);
extern void mq_enqueue_msg(struct msg_queue *q, struct msg *m);
extern struct msg *mq_dequeue_msg(struct msg_queue *q);

/* worker thread */
struct worker {
	pthread_t id;
	void *data;
	int (*func)(void *data);
};

extern int worker_init(struct worker *w);
extern void worker_exit(struct worker *w);
//extern void *worker_run(void *data);

//TODO: following structs will be deprecated in favour of TLVs

/* CMD assoc control request struct */
struct cmd_assoc_control {
	int len;          /* length of the ensuing fields */
	char ifname[16];  /* BSS interface name */
	int enable;       /* 1 or 0 to enable or disable assoc blocking */
	int duration;     /* for how long in seconds */
	int num;          /* number of ensuing STAs to control */
	unsigned char stas[6];     /* array (or atleast 1) of stas */
};


struct radio_attr {
	char ifname[16];       /* interface name of radio */
	unsigned char addr[6]; /* mac address of main radio interface */
} __attribute__ ((packed));

struct bss_attr {
	char ifname[16];         /* interface name of BSS */
	uint32_t bssid_info;     /* as defined in 11k Nbr Req/Rpt */
	unsigned char bssid[6];  /* BSSID */
	uint8_t reg;             /* regulatory */
	uint8_t phy;             /* phymode HT, VHT, ERP etc.*/
	char ssid[33];           /* SSID */
} __attribute__ ((packed));

/* CMD get radio operational info */
struct cmd_get_radio_info {
	int len;                    /* length of ensuing fields */
	int num_radio;              /* number of radios */
	struct radio_attr radios[]; /* array of radio attrs */
};

#define MAX_BSSNUM   4
/* CMD to get BSS operational info */
struct cmd_get_bss_info {
	int len;
	int channel;
	int num_bss;
	struct bss_attr bss[MAX_BSSNUM];
};

#define MAX_STANUM   32
/* CMD to get assoclist */
struct cmd_get_assoclist {
	char ifname[16];
	int num;
	unsigned char sta[6 * MAX_STANUM];
};

/* CMD to set/get parameter */
struct cmd_param {
	char type[128];    /* can be mapped to wireless uci option names */
	int len;           /* length in bytes of value */
	char value[];
} __attribute__((packed));

/* CMD to get BSS operational info */
struct cmd_get_oui {
	int ouis;
	unsigned char oui0[32];
};

/* CMD gets monitored STA's info */
struct cmd_monitor_sta {
	uint8_t addr[6];  /* macaddress of the sta */
	uint8_t bss[6];   /* bss that has seen this sta */
	char rssi[4];     /* rssi as last seen */
	int seen;         /* secs ago */
};

/* CMD steer sta with preflist */
struct cmd_steer_sta {
	uint8_t sta[6];           /* sta's macaddress */
	int num;                  /* number of nbrs */
	unsigned char nbrs[];     /* array of neighbor bssids */
} __attribute__((packed));

/* CMD to disconnect an STA from iface */
struct cmd_disconnect_sta
{
	unsigned char hwaddr[6];
	char iface[16];
} __attribute__((packed));

#endif /* COMM_H */
