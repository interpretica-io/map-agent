#ifndef ZT_H
#define ZT_H
#if (EASYMESH_VERSION > 2)
#ifdef USE_LIBDPP
#ifdef ZEROTOUCH_DPP

#include <stddef.h>
#include <stdint.h>

struct zt_context {
	void *pubkey;
	uint8_t *encoded_frame;
	size_t encoded_framelen;

	/* libztdpp functions */
	void *libztdpp;
	uint8_t *(*dpp_gen_encoded_uri_payload)(void *, void *, const char *, size_t *);
        uint8_t *(*dpp_gen_pa_vsie_frame)(uint8_t *, size_t, size_t *);
};

void *zt_load_pubkey(void);
int libztdpp_open(struct zt_context *zt);
void libztdpp_close(struct zt_context *zt);
#endif
#endif
#endif
#endif
