#ifndef _ENCLAVE_H_
#define _ENCLAVE_H_

#include <assert.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include "sgx_error.h"

#if defined(__cplusplus)
extern "C" {
#endif

void ecall_generate_keypair(void);
void ecall_get_public_key(uint8_t* pubkey, size_t pubkey_size, size_t* actual_size);

#if defined(__cplusplus)
}
#endif

#endif /* !_ENCLAVE_H_ */
