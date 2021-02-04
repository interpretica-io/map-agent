/*
 * agent_tlv_generator.h - tlv building function declarations
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: jakob.olsson@iopsys.eu
 *
 */

#ifndef AGENT_CMDU_GEN_H
#define AGENT_CMDU_GEN_H

struct cmdu_cstruct *agent_gen_ap_autoconfig_search(struct agent *a,
		struct wifi_radio_element *radio, char *intf_name,
		uint8_t profile);
struct cmdu_cstruct *agent_gen_ap_metrics_response(struct agent *a,
		struct cmdu_cstruct *rec_cmdu);

int get_radio_index(struct agent *a, uint8_t *mac);
int get_bss_index(struct wifi_radio_element *radio, uint8_t *bssid);
int get_radio_and_bss_index(struct agent *a, uint8_t *bssid, int *radio_index);
#endif
