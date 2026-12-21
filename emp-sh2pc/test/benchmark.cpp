#include <cstddef>
#include <emp-tool/circuits/aes_128_ctr.h>
#include <emp-tool/circuits/commitment_scheme.h>
#include <emp-tool/circuits/hash_commit.h>
#include <emp-tool/circuits/lowmc_ctr.h>
#include <emp-tool/circuits/sha3_256.h>
#include <emp-tool/emp-tool.h>
#include <emp-sh2pc/emp-sh2pc.h>

#include <cmath>
#include <cstdint>
#include <emp-tool/utils/constants.h>
#include <ostream>
#include <string>
#include <vector>

using namespace emp;

static const std::string uc_dir = std::string(macro_xstr(EMP_CIRCUIT_PATH)) + "fluent_format/";

int port, party;
NetIO* io;

struct RxTx {
	size_t rx;
	size_t tx;
	size_t rx_sum;
	size_t tx_sum;

	RxTx() {
		io->resetRxTxCount();
		rx = 0;
		tx = 0;
		rx_sum = 0;
		tx_sum = 0;
	}
};

std::ostream& operator<<(std::ostream& os, RxTx& comm) {
	return os << comm.rx << ", " << comm.tx << ", ";
}

void updateRxTx(RxTx& comm) {
	comm.rx = io->getRxCount();
	comm.tx = io->getTxCount();
	comm.rx_sum += comm.rx;
	comm.tx_sum += comm.tx;
	io->resetRxTxCount();
}

bool test_baseline(const bool* prog, const std::vector<uint8_t>& in, const std::vector<uint8_t>& out_check, const FluentFormat& c, size_t& communication) {
	RxTx comm;
	if (party == ALICE) {
		std::cout << "baseline, " << std::flush;
	}

	auto start = clock_start();
	setup_bl_semi_honest(io, party); // no shared-PRG

	updateRxTx(comm);
	if (party == ALICE) { // setup
		std::cout << comm;
	}

	Integer Prog(prog, c.input1Size(), ALICE);
	Integer In(c.input2Size(), in.data(), BOB);
	Integer Out(c.outputSize(), 0, PUBLIC);

	updateRxTx(comm);
	if (party == ALICE) { // input sharing
		std::cout << comm;
	}

	c.compute( // no input hardcoding
		(block*)Out.bits.data(),
		(block*)Prog.bits.data(),
		(block*)In.bits.data()
	);

	updateRxTx(comm);
	if (party == ALICE) { // compute
		std::cout << comm;
	}

	std::vector<uint8_t> out(out_check.size());
	Out.reveal<uint8_t>(out.data(), PUBLIC);

	updateRxTx(comm);
	if (party == ALICE) { // reveal, sum
		std::cout << comm;
		std::cout << comm.rx_sum << ", " << comm.tx_sum << ", " << comm.rx_sum + comm.tx_sum << ", , " << time_from_ms(start);
		std::cout << (out == out_check ? ", MATCH" : ", MISMATCH") << std::endl;
	}
	communication = comm.rx_sum + comm.tx_sum;

	finalize_semi_honest();
	return out == out_check;
}

bool test_sharedPRG(const bool* prog, const std::vector<uint8_t>& in, const std::vector<uint8_t>& out_check, const FluentFormat& c, size_t baseline_comm) {
	RxTx comm;
	if (party == ALICE) {
		std::cout << "shared prf, " << std::flush;
	}

	auto start = clock_start();
	setup_semi_honest(io, party); // shared-PRG

	updateRxTx(comm);
	if (party == ALICE) { // setup
		std::cout << comm;
	}

	Integer Prog(prog, c.input1Size(), ALICE);
	Integer In(c.input2Size(), in.data(), BOB);
	Integer Out(c.outputSize(), 0, PUBLIC);

	updateRxTx(comm);
	if (party == ALICE) { // input sharing
		std::cout << comm;
	}

	c.compute( // no input hardcoding
		(block*)Out.bits.data(),
		(block*)Prog.bits.data(),
		(block*)In.bits.data()
	);

	updateRxTx(comm);
	if (party == ALICE) { // compute
		std::cout << comm;
	}

	std::vector<uint8_t> out(out_check.size());
	Out.reveal<uint8_t>(out.data(), PUBLIC);

	updateRxTx(comm);
	if (party == ALICE) { // reveal, sum
		std::cout << comm;
		std::cout << comm.rx_sum << ", " << comm.tx_sum << ", " << comm.rx_sum + comm.tx_sum << ", " << static_cast<double>(comm.rx_sum + comm.tx_sum) / baseline_comm << ", " << time_from_ms(start);
		std::cout << (out == out_check ? ", MATCH" : ", MISMATCH") << std::endl;
	}

	finalize_semi_honest();
	return out == out_check;
}

bool test_inputHardcoding(const bool* prog, const std::vector<uint8_t>& in, const std::vector<uint8_t>& out_check, const FluentFormat& c, size_t baseline_comm) {
	RxTx comm;
	if (party == ALICE) {
		std::cout << "input hardcoding, " << std::flush;
	}

	auto start = clock_start();
	setup_bl_semi_honest(io, party); // no shared-PRG

	updateRxTx(comm);
	if (party == ALICE) { // setup
		std::cout << comm;
	}

	Integer In(c.input2Size(), in.data(), BOB);
	Integer Out(c.outputSize(), 0, PUBLIC);

	updateRxTx(comm);
	if (party == ALICE) { // ipnut sharing
		std::cout << comm;
	}

	c.compute_optimized( // input hardcoding
		(block*)Out.bits.data(),
		prog,
		(block*)In.bits.data()
	);

	updateRxTx(comm);
	if (party == ALICE) { // compute
		std::cout << comm;
	}

	std::vector<uint8_t> out(out_check.size());
	Out.reveal<uint8_t>(out.data(), PUBLIC);

	updateRxTx(comm);
	if (party == ALICE) { // reveal, sum
		std::cout << comm;
		std::cout << comm.rx_sum << ", " << comm.tx_sum << ", " << comm.rx_sum + comm.tx_sum << ", " << static_cast<double>(comm.rx_sum + comm.tx_sum) / baseline_comm << ", " << time_from_ms(start);
		std::cout << (out == out_check ? ", MATCH" : ", MISMATCH") << std::endl;
	}

	finalize_semi_honest();
	return out == out_check;
}

bool test_optimized(const bool* prog, const std::vector<uint8_t>& in, const std::vector<uint8_t>& out_check, const FluentFormat& c, size_t baseline_comm) {
	RxTx comm;
	if (party == ALICE) {
		std::cout << "combined, " << std::flush;
	}

	auto start = clock_start();
	setup_semi_honest(io, party); // shared-PRG

	updateRxTx(comm);
	if (party == ALICE) { // setup
		std::cout << comm;
	}

	Integer Prog(prog, c.input1Size(), ALICE);
	Integer In(c.input2Size(), in.data(), BOB);
	Integer Out(c.outputSize(), 0, PUBLIC);

	updateRxTx(comm);
	if (party == ALICE) { // input sharing
		std::cout << comm;
	}

	c.compute_optimized( // input hardcoding
		(block*)Out.bits.data(),
		prog,
		(block*)In.bits.data(),
		(block*)Prog.bits.data()
	);

	updateRxTx(comm);
	if (party == ALICE) { // compute
		std::cout << comm;
	}

	std::vector<uint8_t> out(out_check.size());
	Out.reveal<uint8_t>(out.data(), PUBLIC);

	updateRxTx(comm);
	if (party == ALICE) { // reveal, sum
		std::cout << comm;
		std::cout << comm.rx_sum << ", " << comm.tx_sum << ", " << comm.rx_sum + comm.tx_sum << ", " << static_cast<double>(comm.rx_sum + comm.tx_sum) / baseline_comm << ", " << time_from_ms(start);
		std::cout << (out == out_check ? ", MATCH" : ", MISMATCH") << std::endl;
	}

	finalize_semi_honest();
	return out == out_check;
}

bool test_dualExecution(const bool* prog, const std::vector<uint8_t>& in,const  std::vector<uint8_t>& out_check, const FluentFormat& c, size_t baseline_comm) {
	RxTx comm;
	if (party == ALICE) {
		std::cout << "dual execution, " << std::flush;
	}

	auto start = clock_start();
	DualExecution de(io, party);

	updateRxTx(comm);
	if (party == ALICE) { // setup
		std::cout << comm << ", , ";
	}

	std::vector<uint8_t> p(std::ceil(c.input1Size() / 8.0));
	from_bool<uint8_t>(prog, p.data(), p.size() * 8);
	std::vector<uint8_t> out(out_check.size());
	de.eval_circuit(
		&c,
		p.data(),
		in.data(),
		out.data()
	);

	updateRxTx(comm);
	if (party == ALICE) { // eval, sum
		std::cout << comm << ", , ";
		std::cout << comm.rx_sum << ", " << comm.tx_sum << ", " << comm.rx_sum + comm.tx_sum << ", " << static_cast<double>(comm.rx_sum + comm.tx_sum) / baseline_comm << ", " << time_from_ms(start);
		std::cout << (out == out_check ? ", MATCH" : ", MISMATCH") << std::endl;
	}

	return out == out_check;
}

bool test_authPFE(CommitmentScheme* cs, const std::vector<uint8_t>& in, const std::vector<uint8_t>& out_check, const std::string& uc_file, size_t baseline_comm) {
	RxTx comm;
	if (party == ALICE) {
		std::cout << "APFE [" << cs->getLabel() << "], " << std::flush;
	}

	auto start = clock_start();
	AuthenticatedPFE apfe(io, party, cs);

	updateRxTx(comm);
	if (party == ALICE) { // setup
		std::cout << comm << ", , ";
	}

	std::vector<uint8_t> out(out_check.size());
	apfe.eval_uc(uc_file, uc_file + ".prog", in.data(), out.data());

	updateRxTx(comm);
	if (party == ALICE) { // eval, sum
		std::cout << comm << ", , ";
		std::cout << comm.rx_sum << ", " << comm.tx_sum << ", " << comm.rx_sum + comm.tx_sum << ", " << static_cast<double>(comm.rx_sum + comm.tx_sum) / baseline_comm << ", " << time_from_ms(start);
		std::cout << (out == out_check ? ", MATCH" : ", MISMATCH") << std::endl;
	}

	return out == out_check;
}

bool test(std::string uc_file) {
	if (party == ALICE) {
		std::cout << "test case, rx setup, tx setup, rx input sharing, tx input sharing, rx compute, tx compute, rx reveal, tx reveal, rx sum, tx sum, sum, improvement, time [ms]" << std::endl;
	}

	FluentFormat c(uc_file);
	bool* prog = new bool[c.input1Size()];
	FluentFormat::read_programming_file(uc_file + ".prog", prog);

	std::vector<CommitmentScheme*> cs = {
		new HashCommitment<SHA3>(),
		new HashCommitment<LowMCHash>(),
		new SCAM<AESCtr, SHA3>(),
		new SCAM<LowMCCtr_small, LowMCHash>(),
		new SCAM<LowMCCtr_fast, LowMCHash>()
	};

	// PLAIN EVALUATION
	std::vector<uint8_t> in(std::ceil(c.input2Size() / 8.0));
	PRG(fix_key).random_data(in.data(), in.size()); // fixed key to let both, alice and bob get the same plain result

	std::vector<uint8_t> out(std::ceil(c.outputSize() / 8.0));
	c.compute_plain(out.data(), prog, in.data());

	// TEST CASES
	size_t bl_comm = 0;
	bool ret = true;
	ret &= test_baseline(prog, in, out, c, bl_comm);
	ret &= test_sharedPRG(prog, in, out, c, bl_comm);
	ret &= test_inputHardcoding(prog, in, out, c, bl_comm);
	ret &= test_optimized(prog, in, out, c, bl_comm);
	ret &= test_dualExecution(prog, in, out, c, bl_comm);
	for (auto& it : cs) {
		ret &= test_authPFE(it, in, out, uc_file, bl_comm);
		delete it;
	}

	return ret;
}

int main(int argc, char** argv) {
	parse_party_and_port(argv, &party, &port);
	io = new NetIO(party == ALICE ? nullptr : "127.0.0.1", port);
	//io = new NetIO(party == ALICE ? nullptr : "172.16.1.11", port);
	assert(argc > 3);

	std::string uc = uc_dir + std::string(argv[3]); // filename of the UC (the progamming file must be in the same location, named uc + ".prog")

	if (party == ALICE) {
		std::cout << std::endl << "testing " << uc << "..." << std::endl;
	}

	bool success = test(uc);
	if (party == ALICE) {
		std::cout << (success ? "DONE" : "FAILED") << std::endl;
	}

	delete io;
	return 0;
}
