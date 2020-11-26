
#ifndef AGENT_MAP_H
#define AGENT_MAP_H


uint8_t *extract_tlv_by_type(struct cmdu_cstruct *cmdu, uint8_t tlv_type);

extern bool is_cmdu_for_us(struct agent *a, uint16_t type);

extern int agent_handle_map_cmd(struct agent *a, char *data, int len);

extern int agent_handle_map_event(struct agent *a, uint16_t cmdutype,
		uint16_t mid, char *rxif, uint8_t *src,
		uint8_t *tlvs, int len);
int build_ap_autoconfig_wsc(void *agent, uint8_t *hwaddr,
		struct wifi_radio_element *radio, int idx);
int agent_send_cmdu(struct agent *a, struct cmdu_cstruct *cmdu);


#endif /* AGENT_MAP_H */
