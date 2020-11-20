
#ifndef AGENT_MAP_H
#define AGENT_MAP_H


extern bool is_cmdu_for_us(struct agent *a, uint16_t type);

extern int agent_handle_map_cmd(struct agent *a, char *data, int len);

extern int agent_handle_map_event(struct agent *a, uint16_t cmdutype,
				  uint16_t mid, char *rxif, uint8_t *src,
				  uint8_t *tlvs, int len);


#endif /* AGENT_MAP_H */
