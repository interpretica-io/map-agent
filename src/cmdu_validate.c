#include "cmdu_validate.h"

#include <1905_tlvs.h>
#include <cmdu.h>
#include <easy/bufutil.h>
#include <easy/utils.h>
#include <easymesh.h>
#include <stdlib.h>

#include "utils/debug.h"

#ifdef EASYMESH_VENDOR_EXT
bool validate_vendor_specific(struct cmdu_buff *cmdu, struct tlv *tlvs[][TLV_MAXNUM], size_t tlvs_size, uint8_t profile)
{
	struct tlv_policy a_policy[] = {
		[0] = { .type = TLV_TYPE_VENDOR_SPECIFIC,
				.present = TLV_PRESENT_OPTIONAL_MORE,
				.minlen = 3,
		},
	};
	int ret;

	trace("%s |" MACFMT "|CMDU: vendor specific\n",
		  __func__, MAC2STR(cmdu->origin));

	ret = cmdu_parse_tlvs(cmdu, tlvs, a_policy, 1);
	if (ret) {
		dbg("%s: parse_tlv failed\n", __func__);
		return false;
	}

	if (!tlvs[0][0]) {
		dbg("%s: Missing one or more mandatory TLV!\n", __func__);
		return false;
	}

	return true;
}
#endif
