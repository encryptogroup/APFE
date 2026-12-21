#include "emp-tool/circuits/aes_128_ctr.h"
#include "aes_128_ctr.h"

using namespace emp;

const std::string AESCtr::LABEL = "AESCtr-128";

AESCtr::AESCtr() : CtrEncryption(BLOCK_SIZE, KEY_SIZE) {}

void AESCtr::encrypt(const uint8_t* key, const uint8_t* iv, const uint8_t* msg, size_t msg_len, uint8_t* out) {
	__m128i key128, iv128; // convert key and IV (nonce) to the correct datatype for aes_128_ctr
	memcpy(&key128, key, KEY_SIZE);
	memcpy(&iv128, iv, KEY_SIZE);

	aes_128_ctr(
		key128,
		iv128,
		msg,
		out,
		msg_len
	);
}

void AESCtr::encrypt(const Bit* key, const Bit* iv, const Bit* msg, const size_t msg_len, Bit* out) {
	AES_128_CTR_Calculator().aes_128_ctr(
		&key->bit,
		&iv->bit,
		&msg->bit,
		&out->bit,
		msg_len
	);
}

std::string AESCtr::getLabel() {
	return LABEL;
}
