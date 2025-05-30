/*
 * libcrypto.h - crypto utility functions header file
 *
 * Copyright (C) 2025 iopsys Software Solutions AB. All rights reserved.
 *
 */

#ifndef LIBCRYPTO_H
#define LIBCRYPTO_H

#include <stdbool.h>

#define SHA256_LENGTH 32

bool update_sha256_hash(void *data, int length, uint8_t *sha256_out);
#endif /* LIBCRYPTO_H */
