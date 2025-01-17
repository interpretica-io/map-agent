
#ifndef	CMDU_VALIDATE
#define CMDU_VALIDATE

#include <cmdu.h>
#include <stdbool.h>
#include <stdint.h>

bool validate_ap_autoconfig_wsc(struct cmdu_buff *cmdu, struct tlv *tv[][TLV_MAXNUM], uint8_t profile);
#ifdef EASYMESH_VENDOR_EXT
bool validate_vendor_specific(struct cmdu_buff *cmdu, struct tlv *tlvs[][TLV_MAXNUM], size_t tlvs_size, uint8_t profile);
#endif

#endif	/* CMDU_VALIDATE */
