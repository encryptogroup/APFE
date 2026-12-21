#include "halfgate_gen.h"

#include "emp-tool/utils/prg.h"

using namespace emp;

block emp::halfgates_garble(block LA0, block A1, block LB0, block B1, block delta, block *table, MITCCRH<8> *mitccrh) {
	bool pa = getLSB(LA0);
	bool pb = getLSB(LB0);
	block HLA0, HA1, HLB0, HB1;
	block tmp, W0;

	block H[4];
	H[0] = LA0;
	H[1] = A1;
	H[2] = LB0;
	H[3] = B1;
	mitccrh->hash_cir<2,2>(H);
	HLA0 = H[0];
	HA1 = H[1];
	HLB0 = H[2];
	HB1 = H[3];

	table[0] = HLA0 ^ HA1;
	table[0] = table[0] ^ (select_mask[pb] & delta);
	W0 = HLA0;
	W0 = W0 ^ (select_mask[pa] & table[0]);
	tmp = HLB0 ^ HB1;
	table[1] = tmp ^ LA0;
	W0 = W0 ^ HLB0;
	W0 = W0 ^ (select_mask[pb] & tmp);

	return W0;
}

HalfGateGen::HalfGateGen(IOChannel * io) : io(io) {
	block tmp[2];
	PRG().random_block(tmp, 2);
	set_delta(tmp[0]);
	io->send_block(tmp+1, 1);
	mitccrh.setS(tmp[1]);
}

void HalfGateGen::set_delta(const block & _delta) {
	delta = set_bit(_delta, 0);
	PRG().random_block(constant, 2);
	io->send_block(constant, 2);
	constant[1] = constant[1] ^ delta;
}

block HalfGateGen::public_label(bool b) {
	return constant[b];
}

block HalfGateGen::and_gate(const block& a, const block& b) {
	block table[2];
	block res = halfgates_garble(a, a^delta, b, b^delta, delta, table, &mitccrh);
	io->send_block(table, 2);
	return res;
}

block HalfGateGen::and_gate(const block& label, const bool plain) {
	bool p = getLSB(label);	// permute bit for the wire label

	block HB[2]; // temporary array for hashing only
	HB[0] = label;
	HB[1] = label^delta;
	mitccrh.hash_cir<1,2>(HB);

	block t = HB[0] ^ HB[1] ^ (select_mask[plain] & delta);
	block W0 = HB[0] ^ (select_mask[p] & t);

	io->send_block(&t, 1);

	return W0;
}

block HalfGateGen::xor_gate(const block&a, const block& b) {
	return a ^ b;
}

block HalfGateGen::not_gate(const block&a) {
	return xor_gate(a, public_label(true));
}

uint64_t HalfGateGen::num_and() {
	return mitccrh.gid/2;
}
