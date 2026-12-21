#include "halfgate_eva.h"

using namespace emp;

block emp::halfgates_eval(block A, block B, const block *table, MITCCRH<8> *mitccrh) {
	block HA, HB, W;
	int sa, sb;

	sa = getLSB(A);
	sb = getLSB(B);

	block H[2];
	H[0] = A;
	H[1] = B;
	mitccrh->hash_cir<2,1>(H);
	HA = H[0];
	HB = H[1];

	W = HA ^ HB;
	W = W ^ (select_mask[sa] & table[0]);
	W = W ^ (select_mask[sb] & table[1]);
	W = W ^ (select_mask[sb] & A);
	return W;
}

HalfGateEva::HalfGateEva(IOChannel* io) : io(io) {
	set_delta();
	block tmp;
	io->recv_block(&tmp, 1);
	mitccrh.setS(tmp);
}

void HalfGateEva::set_delta() {
	io->recv_block(constant, 2);
}

block HalfGateEva::public_label(bool b) {
	return constant[b];
}

uint64_t HalfGateEva::num_and() {
	return mitccrh.gid/2;
}

block HalfGateEva::and_gate(const block& a, const block& b) {
	block table[2];
	io->recv_block(table, 2);
	return halfgates_eval(a, b, table, &mitccrh);
}

block HalfGateEva::and_gate(const block& label, const bool plain) {
	block t;
	io->recv_block(&t, 1);

	bool s = getLSB(label);	// selection bit for the wire label

	block HB = label;
	mitccrh.hash_cir<1,1>(&HB);

	block W = HB ^ (select_mask[s] & t);
	return W;
}

block HalfGateEva::xor_gate(const block& a, const block& b) {
	return a ^ b;
}

block HalfGateEva::not_gate(const block&a) {
	return xor_gate(a, public_label(true));
}
