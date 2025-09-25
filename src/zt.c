#if (EASYMESH_VERSION >= 3)
#ifdef USE_LIBDPP
#ifdef ZEROTOUCH

#include "zt.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <sys/time.h>
#include <dlfcn.h>
#include <time.h>

#include <openssl/bio.h>
#include <openssl/evp.h>
#include <openssl/x509.h>

#include "utils/debug.h"

/* needed library */
#define LIBZTDPP_SOFILE         "/usr/lib/libztdpp.so"
#define PUBKEY_FILE		"/root/pub.der"


void *zt_load_pubkey(void)
{
	EVP_PKEY *pubkey;
	BIO *bio;

	bio = BIO_new_file(PUBKEY_FILE, "rb");
	if (!bio) {
		dbg("%s: Zero-touch public key missing.\n", __func__);
		return NULL;
	}

	pubkey = d2i_PUBKEY_bio(bio, NULL);
	BIO_free(bio);

	if (!pubkey) {
		dbg("%s: Reading public key failed\n", __func__);
		return NULL;
	}

	return (void *)pubkey;
}


int libztdpp_open(struct zt_context *zt)
{
	int ret = 0;

	if (zt->libztdpp || zt->dpp_gen_encoded_uri_payload)
		return -1;

	zt->libztdpp = dlopen(LIBZTDPP_SOFILE, RTLD_NOW | RTLD_GLOBAL);
	if (!zt->libztdpp)
		return errno;

	zt->dpp_gen_encoded_uri_payload = dlsym(zt->libztdpp, "dpp_gen_encoded_uri_payload");
	if (!zt->dpp_gen_encoded_uri_payload) {
		ret = -1;
		goto out_error;
	}

	zt->dpp_gen_pa_vsie_frame = dlsym(zt->libztdpp, "dpp_gen_pa_vsie_frame");
	if (!zt->dpp_gen_pa_vsie_frame) {
		ret = -1;
		goto out_error;
	}

	return 0;

out_error:
	dlclose(zt->libztdpp);
	zt->libztdpp = NULL;
	return ret;
}

void libztdpp_close(struct zt_context *zt)
{
	if (zt && zt->dpp_gen_encoded_uri_payload) {
		zt->dpp_gen_encoded_uri_payload = NULL;
		dlclose(zt->libztdpp);
		zt->libztdpp = NULL;
	}
}
#endif
#endif
#endif
