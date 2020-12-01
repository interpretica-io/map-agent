/*
 * agent_tlv_generator.h - tlv building function declarations
 *
 * Copyright (C) 2020 IOPSYS Software Solutions AB. All rights reserved.
 *
 * Author: jakob.olsson@iopsys.eu
 *
 */

#ifndef CNTLR_TLV_GEN_H
#define CNTLR_TLV_GEN_H

struct tlv_ap_ht_cap *agent_gen_ap_ht_caps(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index);
struct tlv_ap_cap *agent_gen_ap_caps(struct agent *a,
		struct cmdu_cstruct *cmdu);
struct tlv_ap_radio_basic_cap *agent_gen_ap_radio_basic_cap(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index);
struct tlv_ap_vht_cap *agent_gen_ap_vht_caps(struct agent *a,
		struct cmdu_cstruct *cmdu, uint32_t radio_index);
struct tlv_profile2_ap_cap *agent_gen_profile2_ap_cap(struct agent *a);
struct tlv_ap_radio_adv_cap *agent_gen_ap_radio_adv_cap(struct agent *a,
		struct cmdu_cstruct *cmdu, struct wifi_radio_element *radio);
struct tlv_wsc *agent_gen_wsc(struct agent *a, struct cmdu_cstruct *cmdu,
		struct wifi_radio_element *radio);
struct tlv_ch_scan_cap *agent_gen_ch_scan_cap(struct agent *a);
struct tlv_cac_cap *agent_gen_cac_cap(struct agent *a);
struct tlv_metric_collection_interval *agent_gen_metric_collection_interval(struct agent *a);

#endif
