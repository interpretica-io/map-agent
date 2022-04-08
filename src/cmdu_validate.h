
#ifndef	CMDU_VALIDATE
#define CMDU_VALIDATE

bool validate_channel_scan_request(struct cmdu_buff *cmdu, struct tlv *tv[][16]);
bool validate_topology_response(struct cmdu_buff *cmdu, struct tlv *tv[][16]);
bool validate_ap_autoconfig_wsc(struct cmdu_buff *cmdu, struct tlv *tv[][16]);
bool validate_ap_autoconfig_search(struct cmdu_buff *cmdu, struct tlv *tv[][16]);
bool validate_ap_autoconfig_response(struct cmdu_buff *cmdu, struct tlv *tv[][16]);
bool validate_ap_autoconfig_renew(struct cmdu_buff *cmdu, struct tlv *tv[][16]);
bool validate_ap_caps_report(struct cmdu_buff *cmdu, struct tlv *tv[][16]);

#endif	/* CMDU_VALIDATE */
