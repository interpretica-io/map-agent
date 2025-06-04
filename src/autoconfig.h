#ifndef AUTOCONFIG_H
#define AUTOCONFIG_H

#include <stdbool.h>
#include <stdint.h>

#include "utils/libcrypto.h"

#define HEARTBEAT_AUTOCFG_INTERVAL 70

#define AUTOCFG_FILE "/etc/multiap/wsc_m2.json"

enum autocfg_state {
	AUTOCFG_HEARTBEAT,
	AUTOCFG_ACTIVE
};

struct wsc_data {
	uint8_t *m1_frame;
	uint16_t m1_size;
	struct wsc_key *key;
	uint8_t sha256[SHA256_LENGTH];
};

void autoconfig_clean_wsc_hash(struct wsc_data *wsc);
void autoconfig_update_wsc_hash(struct wsc_data *data, uint8_t *new_sha256);
bool autoconfig_has_wsc_changed(struct wsc_data *data,
			  struct tlv *tlvs[][TLV_MAXNUM],
			  size_t tlvs_size,
			  uint8_t *sha256_out);
int autoconfig_radio_hash_to_file(uint8_t *macaddr, uint8_t *sha256);
int autoconfig_radio_hash_from_file(uint8_t *macaddr, uint8_t *sha256_out);
#endif
