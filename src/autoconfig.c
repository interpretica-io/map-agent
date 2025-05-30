/*
 * autoconfig.c - implements autoconfig logic and util functions
 *
 * Copyright (C) 2025 IOPSYS Software Solutions AB. All rights reserved.
 *
 */

#include <stdlib.h>
#include <string.h>

#include <1905_tlvs.h>
#include <i1905_wsc.h>
#include <cmdu.h>
#include <openssl/evp.h>

#include "autoconfig.h"

#include "utils/debug.h"

void autoconfig_clean_wsc_hash(struct wsc_data *data)
{
	memset(data->sha256, 0, SHA256_LENGTH);
}

void autoconfig_update_wsc_hash(struct wsc_data *data, uint8_t *new_sha256)
{
	memcpy(&data->sha256, new_sha256, SHA256_LENGTH);
}

bool autoconfig_has_wsc_changed(struct wsc_data *data,
			  struct tlv *tlvs[][TLV_MAXNUM],
			  size_t tlvs_size,
			  uint8_t *sha256_out)
{
	enum {
		AP_RADIO_ID = 0,
		WSC = 1,
		DEFAULT_8021Q_SETTINGS = 2,
		TRAFFIC_SEPARATION_POLICY = 3,
#if (EASYMESH_VERSION >= 6)
		AP_MLD_CONFIG = 4,
		BACKHAUL_STA_MLD_CONFIG = 5,
		MAX_TLV_TYPES = 6
#else
		MAX_TLV_TYPES = 4
#endif
	};

	uint8_t new_sha256[SHA256_LENGTH];
	uint8_t bssid[6];
	EVP_MD_CTX *ctx;
	int i;
	bool ret = true;

	if (tlvs_size != MAX_TLV_TYPES) {
		err("%s: Unsupported version of CMDU.\n", __func__);
		return true;
	}

	memcpy(bssid, tlvs[AP_RADIO_ID][0]->data, 6);

	/* Calculate SHA-256 hash from all TLVs data */
	ctx = EVP_MD_CTX_new();
	if (!ctx)
		return true;

	if (!EVP_DigestInit_ex(ctx, EVP_sha256(), NULL))
		goto error_cleanup;

	if (!EVP_DigestUpdate(ctx, tlvs[AP_RADIO_ID][0]->data, tlv_length(tlvs[AP_RADIO_ID][0])))
		goto error_cleanup;

	/* Use decrypted data of WSC TLVs */
	i = 0;
	while (i < TLV_MAXNUM && tlvs[WSC][i]) {
		struct wps_credential wps_out = { 0 };
		uint8_t *ext_out = NULL;
		uint16_t ext_len = 0;
		uint16_t m2_len = tlv_length(tlvs[WSC][i]);
		/* It's workaround as wsc_process_m2 modifies m2 buffer */
		uint8_t *m2_tmp = malloc(m2_len);

		if (!m2_tmp)
			goto error_cleanup;

		memcpy(m2_tmp, tlvs[WSC][i]->data, m2_len);

		ret = wsc_process_m2(data->m1_frame,
				     data->m1_size,
				     data->key, m2_tmp, m2_len,
				     &wps_out, &ext_out, &ext_len);

		free(m2_tmp);

		if (ret) {
			ret = false;
			goto error_cleanup;
		}

		if (!EVP_DigestUpdate(ctx, &wps_out, sizeof(wps_out))) {
			free(ext_out);
			goto error_cleanup;
		}

		if (ext_out && !EVP_DigestUpdate(ctx, ext_out, ext_len)) {
			free(ext_out);
			goto error_cleanup;
		}

		free(ext_out);

		++i;
	}

	if (tlvs[DEFAULT_8021Q_SETTINGS][0] &&
	    !EVP_DigestUpdate(ctx, tlvs[DEFAULT_8021Q_SETTINGS][0]->data,
			      tlv_length(tlvs[DEFAULT_8021Q_SETTINGS][0]))) {
		goto error_cleanup;
	}

	if (tlvs[TRAFFIC_SEPARATION_POLICY][0] &&
	    !EVP_DigestUpdate(ctx, tlvs[TRAFFIC_SEPARATION_POLICY][0]->data,
			      tlv_length(tlvs[TRAFFIC_SEPARATION_POLICY][0]))) {
		goto error_cleanup;
	}

#if (EASYMESH_VERSION >= 6)
	if (tlvs[AP_MLD_CONFIG][0] &&
	    !EVP_DigestUpdate(ctx, tlvs[AP_MLD_CONFIG][0]->data,
			      tlv_length(tlvs[AP_MLD_CONFIG][0]))) {
		goto error_cleanup;
	}

	if (tlvs[BACKHAUL_STA_MLD_CONFIG][0] &&
	    !EVP_DigestUpdate(ctx, tlvs[BACKHAUL_STA_MLD_CONFIG][0]->data,
			      tlv_length(tlvs[BACKHAUL_STA_MLD_CONFIG][0]))) {
		goto error_cleanup;
	}
#endif

	if (!EVP_DigestFinal_ex(ctx, new_sha256, NULL))
		goto error_cleanup;

	EVP_MD_CTX_free(ctx);

	dbg("%s: current SHA256: %02x%02x%02x%02x%02x%02x...\n", __func__,
	    data->sha256[0], data->sha256[1],
	    data->sha256[2], data->sha256[3],
	    data->sha256[4], data->sha256[5]);

	dbg("%s: new SHA256:     %02x%02x%02x%02x%02x%02x...\n", __func__,
	    new_sha256[0], new_sha256[1], new_sha256[2], new_sha256[3],
	    new_sha256[4], new_sha256[5]);

	memcpy(sha256_out, new_sha256, SHA256_LENGTH);

	return memcmp(data->sha256, new_sha256, SHA256_LENGTH);

error_cleanup:
	EVP_MD_CTX_free(ctx);
	return ret;
}
