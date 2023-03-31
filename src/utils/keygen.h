#ifndef KEYGEN_H
#define KEYGEN_H

uint8_t *crypto_ec_key_get_ecprivate_key(EVP_PKEY *pkey, bool include_pub,
					 int *outlen);
int ec_gen_keypair(uint8_t **der, int *len);


#endif