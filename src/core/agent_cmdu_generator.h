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
#endif
