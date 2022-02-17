
#include <map2.h>
#include <cmdu.h>
#include "cmdu_validate.h"
#include "debug.h"


bool validate_channel_scan_request(struct cmdu_buff *cmdu, struct tlv *tv[][16])
{
	int ret = 0;
	struct tlv_policy policy[] = {
		[0] = {
			.type = MAP_TLV_CHANNEL_SCAN_REQ,
			.present = TLV_PRESENT_ONE,
			.minlen = 2,
		}
	};

	ret = cmdu_parse_tlvs(cmdu, tv, policy, 1);
	if (ret) {
		dbg("%s: parse_tlv failed\n", __func__);
		return false;
	}

	if (!tv[0][0]) {
		dbg("%s: No CHANNEL_SCAN_REQ_TLV received!!\n", __func__);
		return false;
	}

	if (tv[0][0]) {
		int i, j;
		int offset = 0;
		int num_radio = 0;
		uint8_t *t = NULL;
		uint16_t tlv_len = tlv_length(tv[0][0]);

		t = (uint8_t *)tv[0][0]->data;
		if (!t)
			return false;

		/* offset within provided minlen(2) */
		offset += 1;	/* mode */
		num_radio = t[offset];
		offset += 1;	/* num radio */

		for (i = 0; i < num_radio; i++) {
			int num_opclass = 0;

			if ((offset + 6 + 1) > tlv_len)
				return false;

			offset += 6;	/* radio id */
			num_opclass = t[offset];
			offset += 1;	/* num opclass */

			for (j = 0; j < num_opclass; j++) {
				int num_ch = 0;

				if ((offset + 1 + 1) > tlv_len)
					return false;

				offset += 1;	/* class id */
				num_ch = t[offset];
				offset += 1;	/* num_channel */

				if ((offset + num_ch) > tlv_len)
					return false;

				offset += num_ch;	/* channels */
			}
		}
	}

	return true;
}
