#include "Enclave_t.h"

#include "sgx_trts.h" /* for sgx_ocalloc, sgx_is_outside_enclave */
#include "sgx_lfence.h" /* for sgx_lfence */

#include <errno.h>
#include <mbusafecrt.h> /* for memcpy_s etc */
#include <stdlib.h> /* for malloc/free etc */

#define CHECK_REF_POINTER(ptr, siz) do {	\
	if (!(ptr) || ! sgx_is_outside_enclave((ptr), (siz)))	\
		return SGX_ERROR_INVALID_PARAMETER;\
} while (0)

#define CHECK_UNIQUE_POINTER(ptr, siz) do {	\
	if ((ptr) && ! sgx_is_outside_enclave((ptr), (siz)))	\
		return SGX_ERROR_INVALID_PARAMETER;\
} while (0)

#define CHECK_ENCLAVE_POINTER(ptr, siz) do {	\
	if ((ptr) && ! sgx_is_within_enclave((ptr), (siz)))	\
		return SGX_ERROR_INVALID_PARAMETER;\
} while (0)

#define ADD_ASSIGN_OVERFLOW(a, b) (	\
	((a) += (b)) < (b)	\
)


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

static sgx_status_t SGX_CDECL sgx_ecall_verify_and_encrypt_for_all_players(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_verify_and_encrypt_for_all_players_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_verify_and_encrypt_for_all_players_t* ms = SGX_CAST(ms_ecall_verify_and_encrypt_for_all_players_t*, pms);
	ms_ecall_verify_and_encrypt_for_all_players_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_verify_and_encrypt_for_all_players_t), ms, sizeof(ms_ecall_verify_and_encrypt_for_all_players_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	const uint8_t* _tmp_other_pubkeys = __in_ms.ms_other_pubkeys;
	size_t _tmp_other_pubkeys_size = __in_ms.ms_other_pubkeys_size;
	size_t _len_other_pubkeys = _tmp_other_pubkeys_size;
	uint8_t* _in_other_pubkeys = NULL;
	const uint8_t* _tmp_reports = __in_ms.ms_reports;
	size_t _tmp_reports_size = __in_ms.ms_reports_size;
	size_t _len_reports = _tmp_reports_size;
	uint8_t* _in_reports = NULL;
	const uint8_t* _tmp_expected_hashes = __in_ms.ms_expected_hashes;
	size_t _tmp_expected_hashes_size = __in_ms.ms_expected_hashes_size;
	size_t _len_expected_hashes = _tmp_expected_hashes_size;
	uint8_t* _in_expected_hashes = NULL;
	const size_t* _tmp_other_player_indices = __in_ms.ms_other_player_indices;
	size_t _tmp_other_indices_size = __in_ms.ms_other_indices_size;
	size_t _len_other_player_indices = _tmp_other_indices_size;
	size_t* _in_other_player_indices = NULL;
	uint8_t* _tmp_ciphertexts = __in_ms.ms_ciphertexts;
	size_t _tmp_ciphertexts_size = __in_ms.ms_ciphertexts_size;
	size_t _len_ciphertexts = _tmp_ciphertexts_size;
	uint8_t* _in_ciphertexts = NULL;
	uint8_t* _tmp_validation_signature = __in_ms.ms_validation_signature;
	size_t _tmp_signature_size = __in_ms.ms_signature_size;
	size_t _len_validation_signature = _tmp_signature_size;
	uint8_t* _in_validation_signature = NULL;
	size_t* _tmp_actual_signature_size = __in_ms.ms_actual_signature_size;
	size_t _len_actual_signature_size = sizeof(size_t);
	size_t* _in_actual_signature_size = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_other_pubkeys, _len_other_pubkeys);
	CHECK_UNIQUE_POINTER(_tmp_reports, _len_reports);
	CHECK_UNIQUE_POINTER(_tmp_expected_hashes, _len_expected_hashes);
	CHECK_UNIQUE_POINTER(_tmp_other_player_indices, _len_other_player_indices);
	CHECK_UNIQUE_POINTER(_tmp_ciphertexts, _len_ciphertexts);
	CHECK_UNIQUE_POINTER(_tmp_validation_signature, _len_validation_signature);
	CHECK_UNIQUE_POINTER(_tmp_actual_signature_size, _len_actual_signature_size);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_other_pubkeys != NULL && _len_other_pubkeys != 0) {
		if ( _len_other_pubkeys % sizeof(*_tmp_other_pubkeys) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_other_pubkeys = (uint8_t*)malloc(_len_other_pubkeys);
		if (_in_other_pubkeys == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_other_pubkeys, _len_other_pubkeys, _tmp_other_pubkeys, _len_other_pubkeys)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_reports != NULL && _len_reports != 0) {
		if ( _len_reports % sizeof(*_tmp_reports) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_reports = (uint8_t*)malloc(_len_reports);
		if (_in_reports == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_reports, _len_reports, _tmp_reports, _len_reports)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_expected_hashes != NULL && _len_expected_hashes != 0) {
		if ( _len_expected_hashes % sizeof(*_tmp_expected_hashes) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_expected_hashes = (uint8_t*)malloc(_len_expected_hashes);
		if (_in_expected_hashes == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_expected_hashes, _len_expected_hashes, _tmp_expected_hashes, _len_expected_hashes)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_other_player_indices != NULL && _len_other_player_indices != 0) {
		if ( _len_other_player_indices % sizeof(*_tmp_other_player_indices) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_other_player_indices = (size_t*)malloc(_len_other_player_indices);
		if (_in_other_player_indices == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_other_player_indices, _len_other_player_indices, _tmp_other_player_indices, _len_other_player_indices)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_ciphertexts != NULL && _len_ciphertexts != 0) {
		if ( _len_ciphertexts % sizeof(*_tmp_ciphertexts) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_ciphertexts = (uint8_t*)malloc(_len_ciphertexts)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_ciphertexts, 0, _len_ciphertexts);
	}
	if (_tmp_validation_signature != NULL && _len_validation_signature != 0) {
		if ( _len_validation_signature % sizeof(*_tmp_validation_signature) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_validation_signature = (uint8_t*)malloc(_len_validation_signature)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_validation_signature, 0, _len_validation_signature);
	}
	if (_tmp_actual_signature_size != NULL && _len_actual_signature_size != 0) {
		if ( _len_actual_signature_size % sizeof(*_tmp_actual_signature_size) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_actual_signature_size = (size_t*)malloc(_len_actual_signature_size)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_actual_signature_size, 0, _len_actual_signature_size);
	}
	_in_retval = ecall_verify_and_encrypt_for_all_players((const uint8_t*)_in_other_pubkeys, _tmp_other_pubkeys_size, __in_ms.ms_pubkey_size, (const uint8_t*)_in_reports, _tmp_reports_size, __in_ms.ms_report_size, (const uint8_t*)_in_expected_hashes, _tmp_expected_hashes_size, (const size_t*)_in_other_player_indices, _tmp_other_indices_size, _in_ciphertexts, __in_ms.ms_ciphertext_size, _tmp_ciphertexts_size, _in_validation_signature, _tmp_signature_size, _in_actual_signature_size);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_ciphertexts) {
		if (memcpy_verw_s(_tmp_ciphertexts, _len_ciphertexts, _in_ciphertexts, _len_ciphertexts)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_validation_signature) {
		if (memcpy_verw_s(_tmp_validation_signature, _len_validation_signature, _in_validation_signature, _len_validation_signature)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_actual_signature_size) {
		if (memcpy_verw_s(_tmp_actual_signature_size, _len_actual_signature_size, _in_actual_signature_size, _len_actual_signature_size)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_other_pubkeys) free(_in_other_pubkeys);
	if (_in_reports) free(_in_reports);
	if (_in_expected_hashes) free(_in_expected_hashes);
	if (_in_other_player_indices) free(_in_other_player_indices);
	if (_in_ciphertexts) free(_in_ciphertexts);
	if (_in_validation_signature) free(_in_validation_signature);
	if (_in_actual_signature_size) free(_in_actual_signature_size);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_generate_keypair_and_attestation(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_generate_keypair_and_attestation_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_generate_keypair_and_attestation_t* ms = SGX_CAST(ms_ecall_generate_keypair_and_attestation_t*, pms);
	ms_ecall_generate_keypair_and_attestation_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_generate_keypair_and_attestation_t), ms, sizeof(ms_ecall_generate_keypair_and_attestation_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_pubkey_out = __in_ms.ms_pubkey_out;
	size_t _tmp_pubkey_size = __in_ms.ms_pubkey_size;
	size_t _len_pubkey_out = _tmp_pubkey_size;
	uint8_t* _in_pubkey_out = NULL;
	sgx_report_t* _tmp_report_out = __in_ms.ms_report_out;
	size_t _len_report_out = sizeof(sgx_report_t);
	sgx_report_t* _in_report_out = NULL;
	uint8_t* _tmp_pubkey_hash = __in_ms.ms_pubkey_hash;
	size_t _len_pubkey_hash = 32;
	uint8_t* _in_pubkey_hash = NULL;
	size_t* _tmp_actual_pubkey_size = __in_ms.ms_actual_pubkey_size;
	size_t _len_actual_pubkey_size = sizeof(size_t);
	size_t* _in_actual_pubkey_size = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_pubkey_out, _len_pubkey_out);
	CHECK_UNIQUE_POINTER(_tmp_report_out, _len_report_out);
	CHECK_UNIQUE_POINTER(_tmp_pubkey_hash, _len_pubkey_hash);
	CHECK_UNIQUE_POINTER(_tmp_actual_pubkey_size, _len_actual_pubkey_size);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_pubkey_out != NULL && _len_pubkey_out != 0) {
		if ( _len_pubkey_out % sizeof(*_tmp_pubkey_out) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_pubkey_out = (uint8_t*)malloc(_len_pubkey_out)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_pubkey_out, 0, _len_pubkey_out);
	}
	if (_tmp_report_out != NULL && _len_report_out != 0) {
		if ((_in_report_out = (sgx_report_t*)malloc(_len_report_out)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_report_out, 0, _len_report_out);
	}
	if (_tmp_pubkey_hash != NULL && _len_pubkey_hash != 0) {
		if ( _len_pubkey_hash % sizeof(*_tmp_pubkey_hash) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_pubkey_hash = (uint8_t*)malloc(_len_pubkey_hash)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_pubkey_hash, 0, _len_pubkey_hash);
	}
	if (_tmp_actual_pubkey_size != NULL && _len_actual_pubkey_size != 0) {
		if ( _len_actual_pubkey_size % sizeof(*_tmp_actual_pubkey_size) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_actual_pubkey_size = (size_t*)malloc(_len_actual_pubkey_size)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_actual_pubkey_size, 0, _len_actual_pubkey_size);
	}
	_in_retval = ecall_generate_keypair_and_attestation(_in_pubkey_out, _tmp_pubkey_size, _in_report_out, _in_pubkey_hash, _in_actual_pubkey_size, __in_ms.ms_my_player_index, __in_ms.ms_total_players_in_game);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_pubkey_out) {
		if (memcpy_verw_s(_tmp_pubkey_out, _len_pubkey_out, _in_pubkey_out, _len_pubkey_out)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_report_out) {
		if (memcpy_verw_s(_tmp_report_out, _len_report_out, _in_report_out, _len_report_out)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_pubkey_hash) {
		if (memcpy_verw_s(_tmp_pubkey_hash, _len_pubkey_hash, _in_pubkey_hash, _len_pubkey_hash)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_actual_pubkey_size) {
		if (memcpy_verw_s(_tmp_actual_pubkey_size, _len_actual_pubkey_size, _in_actual_pubkey_size, _len_actual_pubkey_size)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_pubkey_out) free(_in_pubkey_out);
	if (_in_report_out) free(_in_report_out);
	if (_in_pubkey_hash) free(_in_pubkey_hash);
	if (_in_actual_pubkey_size) free(_in_actual_pubkey_size);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_decrypt_and_shuffle(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_decrypt_and_shuffle_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_decrypt_and_shuffle_t* ms = SGX_CAST(ms_ecall_decrypt_and_shuffle_t*, pms);
	ms_ecall_decrypt_and_shuffle_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_decrypt_and_shuffle_t), ms, sizeof(ms_ecall_decrypt_and_shuffle_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	const uint8_t* _tmp_ciphertexts = __in_ms.ms_ciphertexts;
	size_t _tmp_ciphertexts_size = __in_ms.ms_ciphertexts_size;
	size_t _len_ciphertexts = _tmp_ciphertexts_size;
	uint8_t* _in_ciphertexts = NULL;
	uint8_t* _tmp_out_cards = __in_ms.ms_out_cards;
	size_t _tmp_cards_size_bytes = __in_ms.ms_cards_size_bytes;
	size_t _len_out_cards = _tmp_cards_size_bytes;
	uint8_t* _in_out_cards = NULL;
	uint8_t* _tmp_second_hashes = __in_ms.ms_second_hashes;
	size_t _tmp_second_hashes_size = __in_ms.ms_second_hashes_size;
	size_t _len_second_hashes = _tmp_second_hashes_size;
	uint8_t* _in_second_hashes = NULL;
	uint8_t* _tmp_player_hand_hashes = __in_ms.ms_player_hand_hashes;
	size_t _tmp_player_hand_hashes_size = __in_ms.ms_player_hand_hashes_size;
	size_t _len_player_hand_hashes = _tmp_player_hand_hashes_size;
	uint8_t* _in_player_hand_hashes = NULL;
	const uint8_t* _tmp_validation_signatures = __in_ms.ms_validation_signatures;
	size_t _tmp_signatures_size = __in_ms.ms_signatures_size;
	size_t _len_validation_signatures = _tmp_signatures_size;
	uint8_t* _in_validation_signatures = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_ciphertexts, _len_ciphertexts);
	CHECK_UNIQUE_POINTER(_tmp_out_cards, _len_out_cards);
	CHECK_UNIQUE_POINTER(_tmp_second_hashes, _len_second_hashes);
	CHECK_UNIQUE_POINTER(_tmp_player_hand_hashes, _len_player_hand_hashes);
	CHECK_UNIQUE_POINTER(_tmp_validation_signatures, _len_validation_signatures);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_ciphertexts != NULL && _len_ciphertexts != 0) {
		if ( _len_ciphertexts % sizeof(*_tmp_ciphertexts) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_ciphertexts = (uint8_t*)malloc(_len_ciphertexts);
		if (_in_ciphertexts == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_ciphertexts, _len_ciphertexts, _tmp_ciphertexts, _len_ciphertexts)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	if (_tmp_out_cards != NULL && _len_out_cards != 0) {
		if ( _len_out_cards % sizeof(*_tmp_out_cards) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_out_cards = (uint8_t*)malloc(_len_out_cards)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_out_cards, 0, _len_out_cards);
	}
	if (_tmp_second_hashes != NULL && _len_second_hashes != 0) {
		if ( _len_second_hashes % sizeof(*_tmp_second_hashes) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_second_hashes = (uint8_t*)malloc(_len_second_hashes)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_second_hashes, 0, _len_second_hashes);
	}
	if (_tmp_player_hand_hashes != NULL && _len_player_hand_hashes != 0) {
		if ( _len_player_hand_hashes % sizeof(*_tmp_player_hand_hashes) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_player_hand_hashes = (uint8_t*)malloc(_len_player_hand_hashes)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_player_hand_hashes, 0, _len_player_hand_hashes);
	}
	if (_tmp_validation_signatures != NULL && _len_validation_signatures != 0) {
		if ( _len_validation_signatures % sizeof(*_tmp_validation_signatures) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_validation_signatures = (uint8_t*)malloc(_len_validation_signatures);
		if (_in_validation_signatures == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_validation_signatures, _len_validation_signatures, _tmp_validation_signatures, _len_validation_signatures)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	_in_retval = ecall_decrypt_and_shuffle((const uint8_t*)_in_ciphertexts, __in_ms.ms_ciphertext_size, __in_ms.ms_nb_ciphertexts, _tmp_ciphertexts_size, _in_out_cards, __in_ms.ms_cards_size, _tmp_cards_size_bytes, _in_second_hashes, _tmp_second_hashes_size, _in_player_hand_hashes, _tmp_player_hand_hashes_size, (const uint8_t*)_in_validation_signatures, _tmp_signatures_size, __in_ms.ms_signature_size);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_out_cards) {
		if (memcpy_verw_s(_tmp_out_cards, _len_out_cards, _in_out_cards, _len_out_cards)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_second_hashes) {
		if (memcpy_verw_s(_tmp_second_hashes, _len_second_hashes, _in_second_hashes, _len_second_hashes)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_player_hand_hashes) {
		if (memcpy_verw_s(_tmp_player_hand_hashes, _len_player_hand_hashes, _in_player_hand_hashes, _len_player_hand_hashes)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_ciphertexts) free(_in_ciphertexts);
	if (_in_out_cards) free(_in_out_cards);
	if (_in_second_hashes) free(_in_second_hashes);
	if (_in_player_hand_hashes) free(_in_player_hand_hashes);
	if (_in_validation_signatures) free(_in_validation_signatures);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_sign_flop_ready(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_sign_flop_ready_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_sign_flop_ready_t* ms = SGX_CAST(ms_ecall_sign_flop_ready_t*, pms);
	ms_ecall_sign_flop_ready_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_sign_flop_ready_t), ms, sizeof(ms_ecall_sign_flop_ready_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_signature = __in_ms.ms_signature;
	size_t _tmp_signature_size = __in_ms.ms_signature_size;
	size_t _len_signature = _tmp_signature_size;
	uint8_t* _in_signature = NULL;
	size_t* _tmp_actual_signature_size = __in_ms.ms_actual_signature_size;
	size_t _len_actual_signature_size = sizeof(size_t);
	size_t* _in_actual_signature_size = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_signature, _len_signature);
	CHECK_UNIQUE_POINTER(_tmp_actual_signature_size, _len_actual_signature_size);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_signature != NULL && _len_signature != 0) {
		if ( _len_signature % sizeof(*_tmp_signature) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_signature = (uint8_t*)malloc(_len_signature)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_signature, 0, _len_signature);
	}
	if (_tmp_actual_signature_size != NULL && _len_actual_signature_size != 0) {
		if ( _len_actual_signature_size % sizeof(*_tmp_actual_signature_size) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_actual_signature_size = (size_t*)malloc(_len_actual_signature_size)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_actual_signature_size, 0, _len_actual_signature_size);
	}
	_in_retval = ecall_sign_flop_ready(_in_signature, _tmp_signature_size, _in_actual_signature_size);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_signature) {
		if (memcpy_verw_s(_tmp_signature, _len_signature, _in_signature, _len_signature)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_actual_signature_size) {
		if (memcpy_verw_s(_tmp_actual_signature_size, _len_actual_signature_size, _in_actual_signature_size, _len_actual_signature_size)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_signature) free(_in_signature);
	if (_in_actual_signature_size) free(_in_actual_signature_size);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_sign_turn_ready(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_sign_turn_ready_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_sign_turn_ready_t* ms = SGX_CAST(ms_ecall_sign_turn_ready_t*, pms);
	ms_ecall_sign_turn_ready_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_sign_turn_ready_t), ms, sizeof(ms_ecall_sign_turn_ready_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_signature = __in_ms.ms_signature;
	size_t _tmp_signature_size = __in_ms.ms_signature_size;
	size_t _len_signature = _tmp_signature_size;
	uint8_t* _in_signature = NULL;
	size_t* _tmp_actual_signature_size = __in_ms.ms_actual_signature_size;
	size_t _len_actual_signature_size = sizeof(size_t);
	size_t* _in_actual_signature_size = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_signature, _len_signature);
	CHECK_UNIQUE_POINTER(_tmp_actual_signature_size, _len_actual_signature_size);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_signature != NULL && _len_signature != 0) {
		if ( _len_signature % sizeof(*_tmp_signature) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_signature = (uint8_t*)malloc(_len_signature)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_signature, 0, _len_signature);
	}
	if (_tmp_actual_signature_size != NULL && _len_actual_signature_size != 0) {
		if ( _len_actual_signature_size % sizeof(*_tmp_actual_signature_size) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_actual_signature_size = (size_t*)malloc(_len_actual_signature_size)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_actual_signature_size, 0, _len_actual_signature_size);
	}
	_in_retval = ecall_sign_turn_ready(_in_signature, _tmp_signature_size, _in_actual_signature_size);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_signature) {
		if (memcpy_verw_s(_tmp_signature, _len_signature, _in_signature, _len_signature)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_actual_signature_size) {
		if (memcpy_verw_s(_tmp_actual_signature_size, _len_actual_signature_size, _in_actual_signature_size, _len_actual_signature_size)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_signature) free(_in_signature);
	if (_in_actual_signature_size) free(_in_actual_signature_size);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_sign_river_ready(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_sign_river_ready_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_sign_river_ready_t* ms = SGX_CAST(ms_ecall_sign_river_ready_t*, pms);
	ms_ecall_sign_river_ready_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_sign_river_ready_t), ms, sizeof(ms_ecall_sign_river_ready_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_signature = __in_ms.ms_signature;
	size_t _tmp_signature_size = __in_ms.ms_signature_size;
	size_t _len_signature = _tmp_signature_size;
	uint8_t* _in_signature = NULL;
	size_t* _tmp_actual_signature_size = __in_ms.ms_actual_signature_size;
	size_t _len_actual_signature_size = sizeof(size_t);
	size_t* _in_actual_signature_size = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_signature, _len_signature);
	CHECK_UNIQUE_POINTER(_tmp_actual_signature_size, _len_actual_signature_size);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_signature != NULL && _len_signature != 0) {
		if ( _len_signature % sizeof(*_tmp_signature) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_signature = (uint8_t*)malloc(_len_signature)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_signature, 0, _len_signature);
	}
	if (_tmp_actual_signature_size != NULL && _len_actual_signature_size != 0) {
		if ( _len_actual_signature_size % sizeof(*_tmp_actual_signature_size) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_actual_signature_size = (size_t*)malloc(_len_actual_signature_size)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_actual_signature_size, 0, _len_actual_signature_size);
	}
	_in_retval = ecall_sign_river_ready(_in_signature, _tmp_signature_size, _in_actual_signature_size);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_signature) {
		if (memcpy_verw_s(_tmp_signature, _len_signature, _in_signature, _len_signature)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}
	if (_in_actual_signature_size) {
		if (memcpy_verw_s(_tmp_actual_signature_size, _len_actual_signature_size, _in_actual_signature_size, _len_actual_signature_size)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_signature) free(_in_signature);
	if (_in_actual_signature_size) free(_in_actual_signature_size);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_get_flop_if_authorized(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_get_flop_if_authorized_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_get_flop_if_authorized_t* ms = SGX_CAST(ms_ecall_get_flop_if_authorized_t*, pms);
	ms_ecall_get_flop_if_authorized_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_get_flop_if_authorized_t), ms, sizeof(ms_ecall_get_flop_if_authorized_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_flop = __in_ms.ms_flop;
	size_t _tmp_flop_size_bytes = __in_ms.ms_flop_size_bytes;
	size_t _len_flop = _tmp_flop_size_bytes;
	uint8_t* _in_flop = NULL;
	const uint8_t* _tmp_all_player_signatures = __in_ms.ms_all_player_signatures;
	size_t _tmp_signatures_size = __in_ms.ms_signatures_size;
	size_t _len_all_player_signatures = _tmp_signatures_size;
	uint8_t* _in_all_player_signatures = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_flop, _len_flop);
	CHECK_UNIQUE_POINTER(_tmp_all_player_signatures, _len_all_player_signatures);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_flop != NULL && _len_flop != 0) {
		if ( _len_flop % sizeof(*_tmp_flop) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_flop = (uint8_t*)malloc(_len_flop)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_flop, 0, _len_flop);
	}
	if (_tmp_all_player_signatures != NULL && _len_all_player_signatures != 0) {
		if ( _len_all_player_signatures % sizeof(*_tmp_all_player_signatures) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_all_player_signatures = (uint8_t*)malloc(_len_all_player_signatures);
		if (_in_all_player_signatures == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_all_player_signatures, _len_all_player_signatures, _tmp_all_player_signatures, _len_all_player_signatures)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	_in_retval = ecall_get_flop_if_authorized(_in_flop, _tmp_flop_size_bytes, (const uint8_t*)_in_all_player_signatures, _tmp_signatures_size, __in_ms.ms_signature_size);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_flop) {
		if (memcpy_verw_s(_tmp_flop, _len_flop, _in_flop, _len_flop)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_flop) free(_in_flop);
	if (_in_all_player_signatures) free(_in_all_player_signatures);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_get_turn_if_authorized(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_get_turn_if_authorized_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_get_turn_if_authorized_t* ms = SGX_CAST(ms_ecall_get_turn_if_authorized_t*, pms);
	ms_ecall_get_turn_if_authorized_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_get_turn_if_authorized_t), ms, sizeof(ms_ecall_get_turn_if_authorized_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_turn = __in_ms.ms_turn;
	size_t _tmp_turn_size_bytes = __in_ms.ms_turn_size_bytes;
	size_t _len_turn = _tmp_turn_size_bytes;
	uint8_t* _in_turn = NULL;
	const uint8_t* _tmp_all_player_signatures = __in_ms.ms_all_player_signatures;
	size_t _tmp_signatures_size = __in_ms.ms_signatures_size;
	size_t _len_all_player_signatures = _tmp_signatures_size;
	uint8_t* _in_all_player_signatures = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_turn, _len_turn);
	CHECK_UNIQUE_POINTER(_tmp_all_player_signatures, _len_all_player_signatures);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_turn != NULL && _len_turn != 0) {
		if ( _len_turn % sizeof(*_tmp_turn) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_turn = (uint8_t*)malloc(_len_turn)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_turn, 0, _len_turn);
	}
	if (_tmp_all_player_signatures != NULL && _len_all_player_signatures != 0) {
		if ( _len_all_player_signatures % sizeof(*_tmp_all_player_signatures) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_all_player_signatures = (uint8_t*)malloc(_len_all_player_signatures);
		if (_in_all_player_signatures == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_all_player_signatures, _len_all_player_signatures, _tmp_all_player_signatures, _len_all_player_signatures)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	_in_retval = ecall_get_turn_if_authorized(_in_turn, _tmp_turn_size_bytes, (const uint8_t*)_in_all_player_signatures, _tmp_signatures_size, __in_ms.ms_signature_size);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_turn) {
		if (memcpy_verw_s(_tmp_turn, _len_turn, _in_turn, _len_turn)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_turn) free(_in_turn);
	if (_in_all_player_signatures) free(_in_all_player_signatures);
	return status;
}

static sgx_status_t SGX_CDECL sgx_ecall_get_river_if_authorized(void* pms)
{
	CHECK_REF_POINTER(pms, sizeof(ms_ecall_get_river_if_authorized_t));
	//
	// fence after pointer checks
	//
	sgx_lfence();
	ms_ecall_get_river_if_authorized_t* ms = SGX_CAST(ms_ecall_get_river_if_authorized_t*, pms);
	ms_ecall_get_river_if_authorized_t __in_ms;
	if (memcpy_s(&__in_ms, sizeof(ms_ecall_get_river_if_authorized_t), ms, sizeof(ms_ecall_get_river_if_authorized_t))) {
		return SGX_ERROR_UNEXPECTED;
	}
	sgx_status_t status = SGX_SUCCESS;
	uint8_t* _tmp_river = __in_ms.ms_river;
	size_t _tmp_river_size_bytes = __in_ms.ms_river_size_bytes;
	size_t _len_river = _tmp_river_size_bytes;
	uint8_t* _in_river = NULL;
	const uint8_t* _tmp_all_player_signatures = __in_ms.ms_all_player_signatures;
	size_t _tmp_signatures_size = __in_ms.ms_signatures_size;
	size_t _len_all_player_signatures = _tmp_signatures_size;
	uint8_t* _in_all_player_signatures = NULL;
	sgx_status_t _in_retval;

	CHECK_UNIQUE_POINTER(_tmp_river, _len_river);
	CHECK_UNIQUE_POINTER(_tmp_all_player_signatures, _len_all_player_signatures);

	//
	// fence after pointer checks
	//
	sgx_lfence();

	if (_tmp_river != NULL && _len_river != 0) {
		if ( _len_river % sizeof(*_tmp_river) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		if ((_in_river = (uint8_t*)malloc(_len_river)) == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		memset((void*)_in_river, 0, _len_river);
	}
	if (_tmp_all_player_signatures != NULL && _len_all_player_signatures != 0) {
		if ( _len_all_player_signatures % sizeof(*_tmp_all_player_signatures) != 0)
		{
			status = SGX_ERROR_INVALID_PARAMETER;
			goto err;
		}
		_in_all_player_signatures = (uint8_t*)malloc(_len_all_player_signatures);
		if (_in_all_player_signatures == NULL) {
			status = SGX_ERROR_OUT_OF_MEMORY;
			goto err;
		}

		if (memcpy_s(_in_all_player_signatures, _len_all_player_signatures, _tmp_all_player_signatures, _len_all_player_signatures)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}

	}
	_in_retval = ecall_get_river_if_authorized(_in_river, _tmp_river_size_bytes, (const uint8_t*)_in_all_player_signatures, _tmp_signatures_size, __in_ms.ms_signature_size);
	if (memcpy_verw_s(&ms->ms_retval, sizeof(ms->ms_retval), &_in_retval, sizeof(_in_retval))) {
		status = SGX_ERROR_UNEXPECTED;
		goto err;
	}
	if (_in_river) {
		if (memcpy_verw_s(_tmp_river, _len_river, _in_river, _len_river)) {
			status = SGX_ERROR_UNEXPECTED;
			goto err;
		}
	}

err:
	if (_in_river) free(_in_river);
	if (_in_all_player_signatures) free(_in_all_player_signatures);
	return status;
}

SGX_EXTERNC const struct {
	size_t nr_ecall;
	struct {void* ecall_addr; uint8_t is_priv; uint8_t is_switchless;} ecall_table[9];
} g_ecall_table = {
	9,
	{
		{(void*)(uintptr_t)sgx_ecall_verify_and_encrypt_for_all_players, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_generate_keypair_and_attestation, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_decrypt_and_shuffle, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_sign_flop_ready, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_sign_turn_ready, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_sign_river_ready, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_get_flop_if_authorized, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_get_turn_if_authorized, 0, 0},
		{(void*)(uintptr_t)sgx_ecall_get_river_if_authorized, 0, 0},
	}
};

SGX_EXTERNC const struct {
	size_t nr_ocall;
	uint8_t entry_table[1][9];
} g_dyn_entry_table = {
	1,
	{
		{0, 0, 0, 0, 0, 0, 0, 0, 0, },
	}
};


sgx_status_t SGX_CDECL ocall_print_string(const char* str)
{
	sgx_status_t status = SGX_SUCCESS;
	size_t _len_str = str ? strlen(str) + 1 : 0;

	ms_ocall_print_string_t* ms = NULL;
	size_t ocalloc_size = sizeof(ms_ocall_print_string_t);
	void *__tmp = NULL;


	CHECK_ENCLAVE_POINTER(str, _len_str);

	if (ADD_ASSIGN_OVERFLOW(ocalloc_size, (str != NULL) ? _len_str : 0))
		return SGX_ERROR_INVALID_PARAMETER;

	__tmp = sgx_ocalloc(ocalloc_size);
	if (__tmp == NULL) {
		sgx_ocfree();
		return SGX_ERROR_UNEXPECTED;
	}
	ms = (ms_ocall_print_string_t*)__tmp;
	__tmp = (void *)((size_t)__tmp + sizeof(ms_ocall_print_string_t));
	ocalloc_size -= sizeof(ms_ocall_print_string_t);

	if (str != NULL) {
		if (memcpy_verw_s(&ms->ms_str, sizeof(const char*), &__tmp, sizeof(const char*))) {
			sgx_ocfree();
			return SGX_ERROR_UNEXPECTED;
		}
		if (_len_str % sizeof(*str) != 0) {
			sgx_ocfree();
			return SGX_ERROR_INVALID_PARAMETER;
		}
		if (memcpy_verw_s(__tmp, ocalloc_size, str, _len_str)) {
			sgx_ocfree();
			return SGX_ERROR_UNEXPECTED;
		}
		__tmp = (void *)((size_t)__tmp + _len_str);
		ocalloc_size -= _len_str;
	} else {
		ms->ms_str = NULL;
	}

	status = sgx_ocall(0, ms);

	if (status == SGX_SUCCESS) {
	}
	sgx_ocfree();
	return status;
}

