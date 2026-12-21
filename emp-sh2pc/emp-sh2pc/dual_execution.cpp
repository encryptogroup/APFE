#include "dual_execution.h"

#include "emp-sh2pc/sh_gen.h"
#include "emp-sh2pc/sh_eva.h"


using namespace emp;

DualExecution::DualExecution(IOChannel* io, int party) {
	this->is_exec_set = false;
	this->party = party;
	this->io = io;

	if (party == ALICE) {
		HalfGateGen* gen = new HalfGateGen(io);
		circ_exec[0] = gen;
		prot_exec[0] = new SemiHonestGen(io, gen);
		delta = gen->delta;

		circ_exec[1] = new HalfGateEva(io);
		prot_exec[1] = new SemiHonestEva(io, static_cast<HalfGateEva*>(circ_exec[1]));
	} else { // party == BOB
		circ_exec[0] = new HalfGateEva(io);
		prot_exec[0] = new SemiHonestEva(io, static_cast<HalfGateEva*>(circ_exec[0]));

		HalfGateGen* gen = new HalfGateGen(io);
		circ_exec[1] = gen;
		prot_exec[1] = new SemiHonestGen(io, gen);
		delta = gen->delta;
	}

	CLIENT = PUBLIC;
	SERVER = PUBLIC;
}

DualExecution::~DualExecution() {
	delete circ_exec[0];
	delete prot_exec[0];
	delete circ_exec[1];
	delete prot_exec[1];
}

void DualExecution::setExecution(const size_t exec_idx) {
	assert(exec_idx <= 1);

	if (is_exec_set) {
		unsetExecution();
	}

	CircuitExecution::setCircExec(circ_exec[exec_idx]);
	ProtocolExecution::setProtExec(prot_exec[exec_idx]);

	// 0: CLIENT = BOB(2); SERVER = ALICE(1)
	// 1: CLIENT = ALICE(1); SERVER = BOB(2)
	CLIENT = EVALUATOR - exec_idx; // = exec_idx ? ALICE : BOB
	SERVER = GENERATOR + EVALUATOR - CLIENT; // = exec_idx ? BOB : ALICE

	is_exec_set = true;
}

void DualExecution::unsetExecution() {
	CircuitExecution::unsetCircExec();
	ProtocolExecution::unsetProtExec();
	CLIENT = PUBLIC;
	SERVER = PUBLIC;
	is_exec_set = false;
}

void DualExecution::single_execution(const Circuit* circuit, const void* in1, const void* in2, void* out_plain, Integer& out_share) const {
	Integer s(circuit->input1Size(), in1, SERVER);
	Integer c(circuit->input2Size(), in2, CLIENT);

	circuit->compute((block*)out_share.bits.data(), (block*)s.bits.data(), (block*)c.bits.data());

	std::vector<uint8_t> plain(circuit->outputSize());
	out_share.reveal<uint8_t>(plain.data(), EVALUATOR); // the output is revealed to the evaluating party, no matter if it is the server or the client

	// copy only to out, if the evaluating party is calling
	if (party == CLIENT) {
		std::memcpy(out_plain, plain.data(), std::ceil(circuit->outputSize() / 8.0));
	}
}

void DualExecution::prepare_generator_labels(const void* plain, const Integer& zero_shares, block* out_labels) const {
	bool* plain_bits = new bool[zero_shares.size()];
	to_bool(plain_bits, plain, zero_shares.size());

	for (size_t i = 0; i < zero_shares.size(); ++i) {
		out_labels[i] = zero_shares.bits[i].bit;
		if (plain_bits[i]) {
			out_labels[i] ^= delta;
		}
	}

	delete[] plain_bits;
}

void DualExecution::prepare_evaluator_labels(const Integer& output_shares, block* out_labels) const {
	for (size_t i = 0; i < output_shares.size(); ++i) {
		out_labels[i] = output_shares.bits[i].bit;
	}
}

bool DualExecution::verify_labels(const block* labels, const size_t labels_size) const {
	Hash h;
	h.put(labels, labels_size * (sizeof(block) / 8));
	char d[Hash::DIGEST_SIZE];
	h.digest(d);

	// exchange calculated digests
	char d_[Hash::DIGEST_SIZE]; // store received digest
	if (party == ALICE) {
		io->send_data(d, Hash::DIGEST_SIZE);
		io->recv_data(d_, Hash::DIGEST_SIZE);
	} else {
		io->recv_data(d_, Hash::DIGEST_SIZE);
		io->send_data(d, Hash::DIGEST_SIZE);
	}

	// check equality of both digests (self-calculated and received)
	bool cmp = true;
	for (size_t i = 0; i < Hash::DIGEST_SIZE; ++i) {
		if (d[i] != d_[i]) {
			cmp = false;
			break;
		}
	}

	return cmp;
}

bool DualExecution::output_verification(const void* plain, const Integer& share0, const Integer& share1) const {
	assert(share0.size() == share1.size());

	// vector to store the labels to be hashed
	const size_t labels_size = 2 * share0.size();
	block labels[labels_size];

	// fill the labels vector
	if (party == ALICE) { // 0: generator, 1: evaluator
		prepare_generator_labels(plain, share0, labels);
		prepare_evaluator_labels(share1, labels + share0.size());
	} else { // _party == BOB; 0: evaluator, 1: generator
		prepare_evaluator_labels(share0, labels);
		prepare_generator_labels(plain, share1, labels + share0.size());
	}

	return verify_labels(labels, labels_size);
}

bool DualExecution::eval_circuit(const Circuit* circuit, const void* in1, const void* in2, void* out) {
	setExecution(0);
	Integer share0(circuit->outputSize(), 0, PUBLIC);
	single_execution(circuit, in1, in2, out, share0);

	setExecution(1);
	Integer share1(circuit->outputSize(), 0, PUBLIC);
	single_execution(circuit, in1, in2, out, share1);

	unsetExecution();

	return output_verification(out, share0, share1);
}
