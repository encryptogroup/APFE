#include "authPFE.h"
#include <cmath>
#include <cstdint>
#include <vector>

using namespace emp;

AuthenticatedPFE::AuthenticatedPFE(NetIO* io, int party, CommitmentScheme* cs) : DualExecution(io, party) {
	this->cs = cs;
}

AuthenticatedPFE::~AuthenticatedPFE() {}

void AuthenticatedPFE::single_execution(
		const Circuit* circuit,
		const bool* prog, // = in1
		const void* in1, // S
		const void* in2, // C
		const void* mask_circ,
		const std::vector<uint8_t>& mask_comm,
		const std::vector<uint8_t>& secret,
		std::vector<uint8_t>& out_comm_plain,
		Integer& out_comm_share,
		void* out_circ_plain,
		Integer& out_circ_share) const
	{
	auto circ = static_cast<const FluentFormat*>(circuit);
	// COMMITMENT RECALCULATION
	Integer s = Integer(std::ceil(circuit->input1Size() / 8.0) * 8, in1, SERVER);
	Integer sec(secret.size() * 8, secret.data(), SERVER);

	cs->commit(
		sec.bits,
		s.bits,
		out_comm_share.bits
	);

	// mask the commitment output
	Integer comm_mask(mask_comm.size() * 8, mask_comm.data(), CLIENT);
	out_comm_share ^= comm_mask;

	std::vector<uint8_t> comm_plain(out_comm_plain.size());
	out_comm_share.reveal<uint8_t>(comm_plain.data(), EVALUATOR);

	// CIRCUIT EXECUTION
	Integer c(circuit->input2Size(), in2, CLIENT);
	if (SERVER == BOB) {
		//Integer p = Integer(prog, circ->input1Size(), SERVER);
		circ->compute(
			(block*)out_circ_share.bits.data(),
			(block*)s.bits.data(),
			(block*)c.bits.data()
		);
	} else {
		circ->compute_optimized(
			(block*)out_circ_share.bits.data(),
			prog,
			(block*)c.bits.data(),
			(block*)s.bits.data()
		);
	}

	Integer circ_mask(out_circ_share.size(), mask_circ, CLIENT);

	std::vector<uint8_t> plain(std::ceil(circuit->outputSize() / 8.0));
	out_circ_share ^= circ_mask;

	out_circ_share.reveal<uint8_t>(plain.data(), EVALUATOR); // it must be BOB, as in the reveal functions it is assumed that BOB is the evaluator and ALICE the generator!

	// copy only to out, if the evaluating party is calling
	if (party == CLIENT) {
		out_comm_plain = comm_plain;
		std::memcpy(out_circ_plain, plain.data(), plain.size());
	}
}

bool AuthenticatedPFE::output_verification(const std::vector<uint8_t>& comm, const void* plain, const Integer& com_share0, const Integer& com_share1, const Integer& share0, const Integer& share1) const {
	assert(com_share0.size() == com_share1.size());
	assert(comm.size() >= com_share0.size() / 8);
	assert(share0.size() == share1.size());

	const size_t labels_size = 2 * (share0.size() + com_share0.size());
	block* labels = new block[labels_size];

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

	bool ret = verify_labels(labels, labels_size);
	delete[] labels;

	return ret;
}

bool AuthenticatedPFE::commitment_verification(const std::vector<uint8_t>& mask, const std::vector<uint8_t>& orig_comm, std::vector<uint8_t>& masked_comm) const {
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

bool AuthenticatedPFE::eval_auth_circuit(const Circuit* circuit, const bool* prog, const void* in1, const void* in2, void* out) {
	//ALICE commits to her input:
	size_t in1_size = std::ceil(circuit->input1Size() / 8.0); // #bytes
	std::vector<uint8_t> sec(cs->secSize());
	std::vector<uint8_t> comm(cs->commSize(in1_size));

	// commit and share
	if (party == ALICE) {
		cs->sampleSec(sec);
		cs->commit(
			sec.data(),
			(uint8_t*)in1,
			in1_size,
			comm
		);
		io->send_data(comm.data(), comm.size());
	} else {
		io->recv_data(comm.data(), comm.size());
	}

	// sample random mask to blind the computation output
	std::vector<uint8_t> mask_out(std::ceil(circuit->outputSize() / 8.0)); // to mask the output
	std::vector<uint8_t> mask_comm(comm.size()); // to mask the commitment (cipher + hash)

	if (party == BOB) {
		PRG().random_data(mask_out.data(), mask_out.size());
		// clear the padding bits, the in-circuit mask only uses the first outputSize() bits
		if (circuit->outputSize() % 8) {
			mask_out.back() &= (1u << (circuit->outputSize() % 8)) - 1;
		}
		PRG().random_data(mask_comm.data(), mask_comm.size());
	}

	std::vector<uint8_t> commRecalc(comm.size()); // to store the blinded in-circuit recalculation of the commitment

	// first execution
	setExecution(0);
	Integer com_share0(commRecalc.size() * 8, 0, PUBLIC);
	Integer share0(circuit->outputSize(), 0, PUBLIC);
	AuthenticatedPFE::single_execution(circuit, prog, in1, in2, mask_out.data(), mask_comm, sec, commRecalc, com_share0, out, share0); // BOB learns the plain outputs

	// second execution
	setExecution(1);
	Integer com_share1(commRecalc.size() * 8, 0, PUBLIC);
	Integer share1(circuit->outputSize(), 0, PUBLIC);
	AuthenticatedPFE::single_execution(circuit, prog, in1, in2, mask_out.data(), mask_comm, sec, commRecalc, com_share1, out, share1); // ALICE learns the plain outputs

	unsetExecution();

	// verify correct (non-cheated) dual-execution
	bool outVfy = output_verification(commRecalc, out, com_share0, com_share1, share0, share1);
	if (!outVfy) {
		std::cout << "output_verification() failed!" << std::endl;
	}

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
		} else {
			std::cout << "commitment_verification() failed!" << std::endl;
		}
	}

	return ret;
}

bool AuthenticatedPFE::eval_uc(const std::string& uc_file, const std::string& prog_file, const void* in, void* out) {
	// read input files
	FluentFormat c(uc_file);
	std::vector<uint8_t> prog(std::ceil(c.input1Size() / 8.0));
	size_t b_size = prog.size() * 8;
	bool* b = new bool[b_size];

	if (party == ALICE) {
		FluentFormat::read_programming_file(prog_file, b);
		for (size_t i = c.input1Size(); i < b_size; ++i) {
			b[i] = false;
		}
		from_bool<uint8_t>(b, prog.data(), b_size);
	}

	bool ret = eval_auth_circuit(&c, b, prog.data(), in, out);
	delete[] b;
	return ret;
}
