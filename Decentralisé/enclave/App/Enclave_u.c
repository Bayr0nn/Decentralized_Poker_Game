#include "Enclave_u.h"
#include <errno.h>

typedef struct ms_ecall_verify_and_encrypt_for_all_players_t {
	sgx_status_t ms_retval;
	const uint8_t* ms_other_pubkeys;
	size_t ms_other_pubkeys_size;
	size_t ms_pubkey_size;
	const uint8_t* ms_reports;
	size_t ms_reports_size;
	size_t ms_report_size;
	const uint8_t* ms_expected_hashes;
	size_t ms_expected_hashes_size;
	const size_t* ms_other_player_indices;
	size_t ms_other_indices_size;
	uint8_t* ms_ciphertexts;
	size_t ms_ciphertext_size;
	size_t ms_ciphertexts_size;
	uint8_t* ms_validation_signature;
	size_t ms_signature_size;
	size_t* ms_actual_signature_size;
} ms_ecall_verify_and_encrypt_for_all_players_t;

typedef struct ms_ecall_generate_keypair_and_attestation_t {
	sgx_status_t ms_retval;
	uint8_t* ms_pubkey_out;
	size_t ms_pubkey_size;
	sgx_report_t* ms_report_out;
	uint8_t* ms_pubkey_hash;
	size_t* ms_actual_pubkey_size;
	size_t ms_my_player_index;
	size_t ms_total_players_in_game;
} ms_ecall_generate_keypair_and_attestation_t;

typedef struct ms_ecall_decrypt_and_shuffle_t {
	sgx_status_t ms_retval;
	const uint8_t* ms_ciphertexts;
	size_t ms_ciphertext_size;
	size_t ms_nb_ciphertexts;
	size_t ms_ciphertexts_size;
	uint8_t* ms_out_cards;
	size_t ms_cards_size;
	size_t ms_cards_size_bytes;
	uint8_t* ms_second_hashes;
	size_t ms_second_hashes_size;
	uint8_t* ms_player_hand_hashes;
	size_t ms_player_hand_hashes_size;
	const uint8_t* ms_validation_signatures;
	size_t ms_signatures_size;
	size_t ms_signature_size;
} ms_ecall_decrypt_and_shuffle_t;

typedef struct ms_ecall_sign_flop_ready_t {
	sgx_status_t ms_retval;
	uint8_t* ms_signature;
	size_t ms_signature_size;
	size_t* ms_actual_signature_size;
} ms_ecall_sign_flop_ready_t;

typedef struct ms_ecall_sign_turn_ready_t {
	sgx_status_t ms_retval;
	uint8_t* ms_signature;
	size_t ms_signature_size;
	size_t* ms_actual_signature_size;
} ms_ecall_sign_turn_ready_t;

typedef struct ms_ecall_sign_river_ready_t {
	sgx_status_t ms_retval;
	uint8_t* ms_signature;
	size_t ms_signature_size;
	size_t* ms_actual_signature_size;
} ms_ecall_sign_river_ready_t;

typedef struct ms_ecall_get_flop_if_authorized_t {
	sgx_status_t ms_retval;
	uint8_t* ms_flop;
	size_t ms_flop_size_bytes;
	const uint8_t* ms_all_player_signatures;
	size_t ms_signatures_size;
	size_t ms_signature_size;
} ms_ecall_get_flop_if_authorized_t;

typedef struct ms_ecall_get_turn_if_authorized_t {
	sgx_status_t ms_retval;
	uint8_t* ms_turn;
	size_t ms_turn_size_bytes;
	const uint8_t* ms_all_player_signatures;
	size_t ms_signatures_size;
	size_t ms_signature_size;
} ms_ecall_get_turn_if_authorized_t;

typedef struct ms_ecall_get_river_if_authorized_t {
	sgx_status_t ms_retval;
	uint8_t* ms_river;
	size_t ms_river_size_bytes;
	const uint8_t* ms_all_player_signatures;
	size_t ms_signatures_size;
	size_t ms_signature_size;
} ms_ecall_get_river_if_authorized_t;

typedef struct ms_ocall_print_string_t {
	const char* ms_str;
} ms_ocall_print_string_t;

static sgx_status_t SGX_CDECL Enclave_ocall_print_string(void* pms)
{
	ms_ocall_print_string_t* ms = SGX_CAST(ms_ocall_print_string_t*, pms);
	ocall_print_string(ms->ms_str);

	return SGX_SUCCESS;
}

static const struct {
	size_t nr_ocall;
	void * table[1];
} ocall_table_Enclave = {
	1,
	{
		(void*)Enclave_ocall_print_string,
	}
};
sgx_status_t ecall_verify_and_encrypt_for_all_players(sgx_enclave_id_t eid, sgx_status_t* retval, const uint8_t* other_pubkeys, size_t other_pubkeys_size, size_t pubkey_size, const uint8_t* reports, size_t reports_size, size_t report_size, const uint8_t* expected_hashes, size_t expected_hashes_size, const size_t* other_player_indices, size_t other_indices_size, uint8_t* ciphertexts, size_t ciphertext_size, size_t ciphertexts_size, uint8_t* validation_signature, size_t signature_size, size_t* actual_signature_size)
{
	sgx_status_t status;
	ms_ecall_verify_and_encrypt_for_all_players_t ms;
	ms.ms_other_pubkeys = other_pubkeys;
	ms.ms_other_pubkeys_size = other_pubkeys_size;
	ms.ms_pubkey_size = pubkey_size;
	ms.ms_reports = reports;
	ms.ms_reports_size = reports_size;
	ms.ms_report_size = report_size;
	ms.ms_expected_hashes = expected_hashes;
	ms.ms_expected_hashes_size = expected_hashes_size;
	ms.ms_other_player_indices = other_player_indices;
	ms.ms_other_indices_size = other_indices_size;
	ms.ms_ciphertexts = ciphertexts;
	ms.ms_ciphertext_size = ciphertext_size;
	ms.ms_ciphertexts_size = ciphertexts_size;
	ms.ms_validation_signature = validation_signature;
	ms.ms_signature_size = signature_size;
	ms.ms_actual_signature_size = actual_signature_size;
	status = sgx_ecall(eid, 0, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_generate_keypair_and_attestation(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* pubkey_out, size_t pubkey_size, sgx_report_t* report_out, uint8_t* pubkey_hash, size_t* actual_pubkey_size, size_t my_player_index, size_t total_players_in_game)
{
	sgx_status_t status;
	ms_ecall_generate_keypair_and_attestation_t ms;
	ms.ms_pubkey_out = pubkey_out;
	ms.ms_pubkey_size = pubkey_size;
	ms.ms_report_out = report_out;
	ms.ms_pubkey_hash = pubkey_hash;
	ms.ms_actual_pubkey_size = actual_pubkey_size;
	ms.ms_my_player_index = my_player_index;
	ms.ms_total_players_in_game = total_players_in_game;
	status = sgx_ecall(eid, 1, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_decrypt_and_shuffle(sgx_enclave_id_t eid, sgx_status_t* retval, const uint8_t* ciphertexts, size_t ciphertext_size, size_t nb_ciphertexts, size_t ciphertexts_size, uint8_t* out_cards, size_t cards_size, size_t cards_size_bytes, uint8_t* second_hashes, size_t second_hashes_size, uint8_t* player_hand_hashes, size_t player_hand_hashes_size, const uint8_t* validation_signatures, size_t signatures_size, size_t signature_size)
{
	sgx_status_t status;
	ms_ecall_decrypt_and_shuffle_t ms;
	ms.ms_ciphertexts = ciphertexts;
	ms.ms_ciphertext_size = ciphertext_size;
	ms.ms_nb_ciphertexts = nb_ciphertexts;
	ms.ms_ciphertexts_size = ciphertexts_size;
	ms.ms_out_cards = out_cards;
	ms.ms_cards_size = cards_size;
	ms.ms_cards_size_bytes = cards_size_bytes;
	ms.ms_second_hashes = second_hashes;
	ms.ms_second_hashes_size = second_hashes_size;
	ms.ms_player_hand_hashes = player_hand_hashes;
	ms.ms_player_hand_hashes_size = player_hand_hashes_size;
	ms.ms_validation_signatures = validation_signatures;
	ms.ms_signatures_size = signatures_size;
	ms.ms_signature_size = signature_size;
	status = sgx_ecall(eid, 2, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_sign_flop_ready(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* signature, size_t signature_size, size_t* actual_signature_size)
{
	sgx_status_t status;
	ms_ecall_sign_flop_ready_t ms;
	ms.ms_signature = signature;
	ms.ms_signature_size = signature_size;
	ms.ms_actual_signature_size = actual_signature_size;
	status = sgx_ecall(eid, 3, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_sign_turn_ready(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* signature, size_t signature_size, size_t* actual_signature_size)
{
	sgx_status_t status;
	ms_ecall_sign_turn_ready_t ms;
	ms.ms_signature = signature;
	ms.ms_signature_size = signature_size;
	ms.ms_actual_signature_size = actual_signature_size;
	status = sgx_ecall(eid, 4, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_sign_river_ready(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* signature, size_t signature_size, size_t* actual_signature_size)
{
	sgx_status_t status;
	ms_ecall_sign_river_ready_t ms;
	ms.ms_signature = signature;
	ms.ms_signature_size = signature_size;
	ms.ms_actual_signature_size = actual_signature_size;
	status = sgx_ecall(eid, 5, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_get_flop_if_authorized(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* flop, size_t flop_size_bytes, const uint8_t* all_player_signatures, size_t signatures_size, size_t signature_size)
{
	sgx_status_t status;
	ms_ecall_get_flop_if_authorized_t ms;
	ms.ms_flop = flop;
	ms.ms_flop_size_bytes = flop_size_bytes;
	ms.ms_all_player_signatures = all_player_signatures;
	ms.ms_signatures_size = signatures_size;
	ms.ms_signature_size = signature_size;
	status = sgx_ecall(eid, 6, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_get_turn_if_authorized(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* turn, size_t turn_size_bytes, const uint8_t* all_player_signatures, size_t signatures_size, size_t signature_size)
{
	sgx_status_t status;
	ms_ecall_get_turn_if_authorized_t ms;
	ms.ms_turn = turn;
	ms.ms_turn_size_bytes = turn_size_bytes;
	ms.ms_all_player_signatures = all_player_signatures;
	ms.ms_signatures_size = signatures_size;
	ms.ms_signature_size = signature_size;
	status = sgx_ecall(eid, 7, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

sgx_status_t ecall_get_river_if_authorized(sgx_enclave_id_t eid, sgx_status_t* retval, uint8_t* river, size_t river_size_bytes, const uint8_t* all_player_signatures, size_t signatures_size, size_t signature_size)
{
	sgx_status_t status;
	ms_ecall_get_river_if_authorized_t ms;
	ms.ms_river = river;
	ms.ms_river_size_bytes = river_size_bytes;
	ms.ms_all_player_signatures = all_player_signatures;
	ms.ms_signatures_size = signatures_size;
	ms.ms_signature_size = signature_size;
	status = sgx_ecall(eid, 8, &ocall_table_Enclave, &ms);
	if (status == SGX_SUCCESS && retval) *retval = ms.ms_retval;
	return status;
}

