#ifndef DPP_H
#define DPP_H

/* TOOD: lazy */
#include "wifidefs.h"
#include <dpputils.h>

#define FRAME_DST_ENROLLEE(type) \
		((type == DPP_PA_AUTHENTICATION_REQ) || \
		 (type == DPP_PA_AUTHENTICATION_CONF))

#define DPP_KEY_FILE "/etc/multiap/dpp_keys.json"


enum dpp_responder_state {
	DPP_BOOSTRAPPING,
	DPP_AUTHENTICATING,
	DPP_AUTHENTICATED
};

/* taken from dpp.h */
enum dpp_bootstrap_type {
	DPP_BOOTSTRAP_QR_CODE_WIFI,
	DPP_BOOTSTRAP_PKEX,
	DPP_BOOTSTRAP_NFC_URI,
};

struct dpp_frame {
	uint8_t type;
	uint16_t len;
	uint8_t *data;
	struct timespec time;

	struct list_head list;
};

struct dpp_chirp {
	struct agent *a;
	//uint8_t hashlen;
	uint8_t hash[32]; /* derived from DPP frame(s) */

	struct dpp_frame *auth_req;

	struct uloop_fd chirp_fd;
	struct list_head list;
	struct atimer timeout;
};

enum dpp_onboarded {
	DPP_CONFOBJ_SSID  = 1 << 0,
	DPP_CONFOBJ_KEY  = 1 << 1,
	DPP_CONFOBJ_AKM  = 1 << 2,
	DPP_CONNECTOR  = 1 << 3,
	DPP_CSIGN = 1 << 4,
	DPP_NETACCESSKEY = 1 << 5
};

struct dpp_creds {
	uint16_t stored; /* TODO: rename */

	char ssid[33];
	char key[65];
	char akm[32];
	char *connector;
	char *csign;
	char *netaccesskey;
};

struct dpp_chan {
	uint8_t channel;
	uint8_t opclass;
	uint32_t freq;
};

#define DPP_MAX_CH_OPCLASS 16
/* TODO: this struct should be linked against a node? */
struct dpp_enrollee {
	struct agent *a;
	uint8_t mac[6];
	char uri[128];

	bool onboarded;
	uint8_t bootstrap_id;

	enum wifi_band band;
	int num_chan;
	struct dpp_chan chan[DPP_MAX_CH_OPCLASS];
	enum dpp_bootstrap_type type;

	struct dpp_chirp *chirp;

	struct list_head framelist;
	struct list_head list;
};

struct dpp_context_wifi {
	struct uloop_fd dpp_sk;
	int dpp_fd;

	int ec_len;
	uint8_t *ec_key;

	struct list_head chirplist;
	struct list_head enrolleelist;
};

struct netif_bk;
struct agent;
enum dpp_event;

char *agent_get_backhaul_hex(struct agent *a, enum wifi_band band,
			   char *encryption, char *hex_ssid, char *hex_key);

const char *dpp_type2str(enum dpp_bootstrap_type type);
const char *dpp_frame_type2str(uint8_t type);
const char *dpp_state2str(enum dpp_responder_state state);

uint8_t dpp_get_pub_af_type(const uint8_t *frame, uint16_t framelen);
uint8_t dpp_get_gas_frame_type(const uint8_t *frame, uint16_t framelen);
uint8_t dpp_get_frame_type(const uint8_t *frame, uint16_t framelen);

struct dpp_chirp *dpp_chirp_get(struct agent *a, uint8_t *hash);
struct dpp_chirp *dpp_chirp_alloc(struct agent *a, uint8_t *hash);


struct dpp_enrollee *dpp_enrollee_get(struct agent *a, uint8_t *mac);
struct dpp_enrollee *dpp_enrollee_alloc(struct agent *a, uint8_t *mac);
void dpp_enrollee_free(struct dpp_enrollee *e);

enum wifi_band wifi_channel_to_band(uint8_t channel);

/* TODO: how to combine with dpp_gen_uri()? */
int dpp_gen_uri_wifi(struct netif_bk *bk);
int dpp_del_uri(struct netif_bk *bk);
int dpp_chirp(struct netif_bk *bk);
int dpp_listen_enrollee(struct netif_bk *bk);
int dpp_parse_uri_chan_list(struct agent *a, struct dpp_enrollee *e, char *uri);
void dpp_sta_event_handler(void *c, struct blob_attr *msg);

int dpp_enrollee_update_hash(struct agent *a,
			     struct dpp_enrollee *e,
			     uint8_t len, uint8_t *hash);
struct dpp_frame *dpp_enrollee_get_frame(struct agent *a,
					 struct dpp_enrollee *e, uint8_t type);
struct dpp_frame *dpp_enrollee_add_frame(struct agent *a,
					 struct dpp_enrollee *e,
					 uint8_t type, uint16_t len,
					 uint8_t *data);


int dpp_get_keys(struct agent *a);
int dpp_gen_keypair(struct agent *a);

void dpp_period_chirp(atimer_t *t);

void dpp_configurator_evh(void *agent, struct blob_attr *msg);
void dpp_enrollee_evh(void *agent, struct blob_attr *msg);

uint16_t dpp_get_controller_tcp_port(struct agent *a, enum wifi_band band);

void dpp_event_uloop_cb(struct uloop_fd *fd, unsigned int events);

int dpp_init_context(struct agent *a);

int dpp_frame_handler(void *dpp, uint8_t *smac, enum dpp_event ev,
		      uint8_t *frame, size_t framelen);

void dpp_legacy_timeout_cb(atimer_t *t);
#endif
