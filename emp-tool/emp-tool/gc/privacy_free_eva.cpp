#include "privacy_free_eva.h"

using namespace emp;

block emp::privacy_free_eval(block A, block B, const block &table, uint64_t idx,
	const AES_KEY *key) {
	block HA, W;
	bool sa;
	block tweak;

	sa = getLSB(A);

	tweak = makeBlock(2 * idx, (uint64_t) 0);

	{
		block tmp, mask;

		tmp = sigma(A) ^ tweak;
		mask = tmp;
		AES_ecb_encrypt_blks(&tmp, 1, key);
		HA = tmp ^ mask;
	}
	if (sa) {
		*((char *) &HA) |= 0x01;
		W = HA ^ table[0];
		W = W ^ B;
	} else {
		*((char *) &HA) &= 0xfe;
		W = HA;
	}
	return W;
}

PrivacyFreeEva::PrivacyFreeEva(IOChannel* io) :io(io) {
	set_delta();
}

void PrivacyFreeEva::set_delta() {
	io->recv_block(constant, 2);
}

bool PrivacyFreeEva::is_public(const block & b, int party) {
	return false;
}

block PrivacyFreeEva::public_label(bool b) {
	return constant[b];
}

block PrivacyFreeEva::and_gate(const block& a, const block& b) {
	block table;
	io->recv_block(&table, 1);
	return privacy_free_eval(a, b, table, gid++, &prp.aes);
}

block PrivacyFreeEva::xor_gate(const block& a, const block& b) {
	return a^b;
}

block PrivacyFreeEva::not_gate(const block& a) {
	return a ^ public_label(true);
}

uint64_t PrivacyFreeEva::num_and() {
	return gid;
}
