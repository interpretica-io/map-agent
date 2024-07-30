
#ifndef	CMDU_VALIDATE
#define CMDU_VALIDATE

bool validate_channel_scan_request(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], uint8_t profile);
bool validate_topology_response(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], uint8_t profile);
bool validate_ap_autoconfig_wsc(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], uint8_t profile);
bool validate_ap_autoconfig_search(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], uint8_t profile);
bool validate_ap_autoconfig_response(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], uint8_t profile);
bool validate_ap_autoconfig_renew(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], uint8_t profile);
bool validate_ap_caps_report(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], uint8_t profile);

#if (EASYMESH_VERSION > 2)
/**
 * @enum enum direct_encap_dpp_order
 * @brief specifies order of output TLVs and max. number of different TLVs
 *		for validate_direct_encap_dpp function.
 */
enum proxied_encap_dpp_order {
	PROXIED_ENCAP_1905_ENCAP_DPP_IDX, // 0
	PROXIED_ENCAP_CHIRP_VALUE_IDX,

	PROXIED_ENCAP_DPP_MAX_NUMBER_OF_TLV_TYPES
};

bool validate_proxied_encap_dpp(struct cmdu_buff *cmdu, struct tlv *tlvs[][TLV_MAXNUM]);


enum direct_encap_dpp_order {
	DIRECT_ENCAP_DPP_MESSAGE_IDX, // 0

	DIRECT_ENCAP_DPP_MAX_NUMBER_OF_TLV_TYPES
};
bool validate_direct_encap_dpp(struct cmdu_buff *cmdu, struct tlv *tlvs[][TLV_MAXNUM]);


/**
 * @enum enum dpp_bootstraping_uri_notification_order
 * @brief specifies order of output TLVs and max. number of different TLVs
 *              for validate_dpp_bootstraping_uri_notification function.
 */
enum dpp_bootstraping_uri_notification_order {
        DPP_BOOTSTRAP_URI_NOTIF_IDX, // 0

        DPP_BOOTSTRAP_URI_NOTIF_MAX_NUMBER_OF_TLV_TYPES
};

bool validate_dpp_bootstraping_uri_notification(struct cmdu_buff *cmdu,
                                       struct tlv *tlvs[][TLV_MAXNUM]);

/**
 * @enum enum bss_configuration_response_tlvs_order
 * @brief specifies order of output TLVs and max. number of different TLVs
 *		for validate_bss_configuration_response function.
 */
enum bss_configuration_response_tlvs_order {
	BSS_CFG_RESP_BSS_CONFIG_RESPONSE_IDX, // 0
	BSS_CFG_RESP_DEFAULT_8021Q_SETTINGS_IDX,
	BSS_CFG_RESP_TRAFFIC_SEPARATION_POLICY_IDX,

	BSS_CFG_RESP_MAX_NUMBER_OF_TLV_TYPES
};

bool validate_bss_configuration_response(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], uint8_t profile);
bool validate_agent_list(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], size_t tv_size, uint8_t profile);
#endif /* EASYMESH_VERSION > 2 */

#if (EASYMESH_VERSION >= 6)
bool validate_ap_mld_config_request(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], size_t tlvs_size, uint8_t profile);
bool validate_bsta_mld_config_request(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], size_t tlvs_size, uint8_t profile);
#endif

#ifdef EASYMESH_VENDOR_EXT
bool validate_vendor_specific(struct cmdu_buff *cmdu, struct tlv *tlvs[][TLV_MAXNUM], size_t tlvs_size, uint8_t profile);
#endif
#endif	/* CMDU_VALIDATE */
