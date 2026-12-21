#include "auth2pc.h"

using namespace emp;

typedef SCAM<LowMCCtr_small, LowMCHash> SCAM_lmc;

Authenticated2PC::Authenticated2PC(NetIO* io, int party) : DualExecution(io, party) {}

Authenticated2PC::~Authenticated2PC() {}

void Authenticated2PC::single_execution(
		const Circuit* circuit,
		const void* in1, // S
		const void* in2, // C
		const void* mask_circ,
		const std::vector<uint8_t>& mask_comm,
		const SCAM_lmc::Secret& secret,
		SCAM_lmc::Commitment& out_comm_plain,
		Integer& out_comm_share,
		void* out_circ_plain,
		Integer& out_circ_share) const
	{
	// COMMITMENT RECALCULATION
	Integer s = Integer(std::ceil(circuit->input1Size() / 8.0) * 8, in1, SERVER);
	Integer sec(secret.size() * 8, secret.data(), SERVER);

	SCAM_lmc::recalc(
		sec.bits,
		s.bits,
		out_comm_share.bits
	);

	// mask the commitment output
	Integer comm_mask(mask_comm.size() * 8, mask_comm.data(), CLIENT);
	out_comm_share ^= comm_mask;

	SCAM_lmc::Commitment commNN_plain(out_comm_plain.cipherSize());
	out_comm_share.reveal<uint8_t>(commNN_plain.data(), EVALUATOR);

	// CIRCUIT EXECUTION
	Integer c(circuit->input2Size(), in2, CLIENT);
	circuit->compute((block*)out_circ_share.bits.data(), (block*)s.bits.data(), (block*)c.bits.data());

	// mask the circuit output
	Integer circ_mask(out_circ_share.size(), mask_circ, CLIENT);
	out_circ_share ^= circ_mask;

	std::vector<uint8_t> plain(circuit->outputSize() / 8);
	out_circ_share.reveal<uint8_t>(plain.data(), EVALUATOR); // it must be BOB, as in the reveal functions it is assumed that BOB is the evaluator and ALICE the generator!

	// copy only to out, if the evaluating party is calling
	if (party == CLIENT) {
		out_comm_plain = commNN_plain;
		std::memcpy(out_circ_plain, plain.data(), plain.size());
	}
}

bool Authenticated2PC::output_verification(const SCAM_lmc::Commitment& comm, const void* plain, const Integer& com_share0, const Integer& com_share1, const Integer& share0, const Integer& share1) const {
	assert(com_share0.size() == com_share1.size());
	assert(comm.size() >= com_share0.size() / 8);
	assert(share0.size() == share1.size());

	const size_t labels_size = 2 * (share0.size() + com_share0.size());
	block labels[labels_size];

	if (party == ALICE) { // first generator, then evaluator
		block* lbls = labels;

		prepare_generator_labels(plain, share0, lbls);
		lbls += share0.size();
		prepare_generator_labels(comm.data(), com_share0, lbls);
		lbls += com_share0.size();

		prepare_evaluator_labels(share1, lbls);
		lbls += share1.size();
		prepare_evaluator_labels(com_share0, lbls);
	} else { // party == BOB
		block* lbls = labels;

		prepare_evaluator_labels(share0, lbls);
		lbls += share0.size();
		prepare_evaluator_labels(com_share0, lbls);
		lbls += com_share0.size();

		prepare_generator_labels(plain, share1, lbls);
		lbls += share1.size();
		prepare_generator_labels(comm.data(), com_share1, lbls);
	}

	return verify_labels(labels, labels_size);
}

bool Authenticated2PC::commitment_verification(const SCAM_lmc::Commitment& mask, const SCAM_lmc::Commitment& orig_comm, SCAM_lmc::Commitment& masked_comm) const {
	bool vfy = false;

	if (party == ALICE) {
		io->recv_bool(&vfy, 1);
	} else { // party == BOB
		// unblind the cipher and hash
		for (size_t i = 0; i < masked_comm.size(); ++i) {
			masked_comm[i] ^= mask[i];
		}

		// compare with initial received commitment
		vfy = (orig_comm == masked_comm);

		io->send_bool(&vfy, 1);
	}

	return vfy;
}

bool Authenticated2PC::eval_circuit(const Circuit* circuit, const void* in1, const void* in2, void* out) {
	//ALICE commits to her input:
	SCAM_lmc::Secret sec;
	SCAM_lmc::Commitment comm(std::ceil(circuit->input1Size() / 8.0));

	// commit and share
	if (party == ALICE) {
		sec.sample();
		comm = SCAM_lmc::commit(sec, in1, comm.cipherSize());
		io->send_data(comm.data(), comm.size());
	} else {
		io->recv_data(comm.data(), comm.size());
	}

	// sample random mask to blind the computation output
	std::vector<uint8_t> mask_out(std::ceil(circuit->outputSize() / 8.0)); // to mask the output
	SCAM_lmc::Commitment mask_comm(comm.cipherSize()); // to mask the commitment (cipher + hash)

	if (party == BOB) {
		PRG().random_data(mask_out.data(), mask_out.size());
		PRG().random_data(mask_comm.data(), mask_comm.size());
	}

	SCAM_lmc::Commitment commRecalc(comm.cipherSize()); // to store the blinded in-circuit recalculation of the commitment

	// first execution
	setExecution(0);
	Integer com_share0(commRecalc.size() * 8, 0, PUBLIC);
	Integer share0(circuit->outputSize(), 0, PUBLIC);
	single_execution(circuit, in1, in2, mask_out.data(), mask_comm, sec, commRecalc, com_share0, out, share0); // BOB learns the plain outputs

	// second execution
	setExecution(1);
	Integer com_share1(commRecalc.size() * 8, 0, PUBLIC);
	Integer share1(circuit->outputSize(), 0, PUBLIC);
	single_execution(circuit, in1, in2, mask_out.data(), mask_comm, sec, commRecalc, com_share1, out, share1); // ALICE learns the plain outputs

	unsetExecution();

	// verify correct (non-cheated) dual-execution
	bool outVfy = output_verification(commRecalc, out, com_share0, com_share1, share0, share1);

	bool ret = false;
	// reveal real output
	if (outVfy) {
		ret = commitment_verification(mask_comm, comm, commRecalc);

		if (ret) {
			if (party == ALICE) {
				io->recv_data(mask_out.data(), mask_out.size());
			} else { // party == BOB
				io->send_data(mask_out.data(), mask_out.size());
			}

			// unblind the output
			for (size_t i = 0; i < mask_out.size(); ++i) {
				static_cast<uint8_t*>(out)[i] ^= mask_out[i];
			}
		}
	}

	return ret;
}

bool Authenticated2PC::eval_uc(const std::string& uc_file, const std::string& prog_file, const void* in, void* out) {
	// read input files
	FluentFormat c(uc_file);
	std::vector<uint8_t> prog(std::ceil(c.input1Size() / 8.0));

	if (party == ALICE) {
		size_t b_size = prog.size() * 8;
		bool b[b_size];
		FluentFormat::read_programming_file(prog_file, b);
		for (size_t i = c.input1Size(); i < b_size; ++i) {
			b[i] = 0;
		}
		from_bool<uint8_t>(b, prog.data(), b_size);
	}

	return eval_circuit(&c, prog.data(), in, out);
}
