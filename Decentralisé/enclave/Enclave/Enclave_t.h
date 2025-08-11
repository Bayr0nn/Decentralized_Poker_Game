#ifndef ENCLAVE_T_H__
#define ENCLAVE_T_H__

#include <stdint.h>
#include <wchar.h>
#include <stddef.h>
#include "sgx_edger8r.h" /* for sgx_ocall etc. */

#include "sgx_report.h"

#include <stdlib.h> /* for size_t */

#define SGX_CAST(type, item) ((type)(item))

#ifdef __cplusplus
extern "C" {
#endif

sgx_status_t ecall_verify_and_encrypt_for_all_players(const uint8_t* other_pubkeys, size_t other_pubkeys_size, size_t pubkey_size, const uint8_t* reports, size_t reports_size, size_t report_size, const uint8_t* expected_hashes, size_t expected_hashes_size, const size_t* other_player_indices, size_t other_indices_size, uint8_t* ciphertexts, size_t ciphertext_size, size_t ciphertexts_size, uint8_t* validation_signature, size_t signature_size, size_t* actual_signature_size);
sgx_status_t ecall_generate_keypair_and_attestation(uint8_t* pubkey_out, size_t pubkey_size, sgx_report_t* report_out, uint8_t* pubkey_hash, size_t* actual_pubkey_size, size_t my_player_index, size_t total_players_in_game);
sgx_status_t ecall_decrypt_and_shuffle(const uint8_t* ciphertexts, size_t ciphertext_size, size_t nb_ciphertexts, size_t ciphertexts_size, uint8_t* out_cards, size_t cards_size, size_t cards_size_bytes, uint8_t* second_hashes, size_t second_hashes_size, uint8_t* player_hand_hashes, size_t player_hand_hashes_size, const uint8_t* validation_signatures, size_t signatures_size, size_t signature_size);
sgx_status_t ecall_sign_flop_ready(uint8_t* signature, size_t signature_size, size_t* actual_signature_size);
sgx_status_t ecall_sign_turn_ready(uint8_t* signature, size_t signature_size, size_t* actual_signature_size);
sgx_status_t ecall_sign_river_ready(uint8_t* signature, size_t signature_size, size_t* actual_signature_size);
sgx_status_t ecall_get_flop_if_authorized(uint8_t* flop, size_t flop_size_bytes, const uint8_t* all_player_signatures, size_t signatures_size, size_t signature_size);
sgx_status_t ecall_get_turn_if_authorized(uint8_t* turn, size_t turn_size_bytes, const uint8_t* all_player_signatures, size_t signatures_size, size_t signature_size);
sgx_status_t ecall_get_river_if_authorized(uint8_t* river, size_t river_size_bytes, const uint8_t* all_player_signatures, size_t signatures_size, size_t signature_size);

sgx_status_t SGX_CDECL ocall_print_string(const char* str);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
