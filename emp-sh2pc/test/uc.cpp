#include <ctime>
#include <emp-sh2pc/semihonest.h>
#include <emp-tool/circuits/integer.h>
#include <emp-tool/emp-tool.h>
#include <emp-tool/utils/constants.h>
#include <emp-tool/utils/utils.h>
#include <iomanip>

static const std::string test_circuit_path = std::string(macro_xstr(EMP_CIRCUIT_PATH)) + "fluent_format/";

int port, party;
NetIO* io = nullptr;

template<typename T>
bool test(const std::string& uc_file, const std::vector<T>& in, const T& out_check) {
	bool success = true;

	FluentFormat c(uc_file);
	bool prog[c.input1Size()];
	if (party == ALICE) {
		FluentFormat::read_programming_file(uc_file + ".prog", prog);
	}
	T out;

	// NORMAL EVALUATION
	if (party == BOB) std::cout << "NORMAL...    ";
	io->resetRxTxCount();
	auto start = clock_start();

	Integer Prog(prog, c.input1Size(), ALICE);
	Integer In(c.input2Size(), in.data(), BOB);
	Integer Out(c.outputSize(), 0, PUBLIC);
	c.compute(
		(block*)Out.bits.data(),
		(block*)Prog.bits.data(),
		(block*)In.bits.data()
	);
	Out.reveal<T>(&out, PUBLIC);

	if (party == BOB) {
		if (out == out_check) {
			std::cout << "success (sent " << io->getTxCount() << " B)";
		} else {
			success = false;
			std::cout << "failed";
		}
		std::cout << std::endl;
	}

	// OPTIMIZED EVALUATION
	if (party == BOB) std::cout << "OPTIMIZED... ";
	int tx = io->getTxCount();
	io->resetRxTxCount();
	start = clock_start();

	c.compute_optimized(
		(block*)Out.bits.data(),
		prog,
		(block*)In.bits.data(),
		(block*)Prog.bits.data()
	);
	Out.reveal<T>(&out, PUBLIC);

	if (party == BOB) {
		if (out == out_check) {
			int tx_diff = io->getTxCount() - tx;
			double tx_rel = (tx_diff * 1.0 / tx) * 100;
			std::cout << "success (sent " << io->getTxCount() << " B; " << ((tx_diff >= 0) ? "+" : "") << tx_diff << " B = " << std::setprecision(2) << tx_rel << "%)";
		} else {
			success = false;
			std::cout << "failed";
		}
		std::cout << std::endl;
	}

	return success;
}

uint8_t rev(uint8_t in) {
	uint8_t ret = 0;
	uint8_t c1 = 1;
	for (int i = 0; i < 8; ++i) {
		ret |= ((c1 & (in >> i)) << (7-i));
	}
	return ret;
}

bool test_simple() {
	if (party == BOB) std::cout << "Test SIMPLE:" << std::endl;
	static const std::string uc_file = test_circuit_path + "simple_UC.spfe";

	std::vector<uint8_t> in(2);
	uint8_t out_check = 0;

	if (party == BOB) {
		in = {rev(0xff), rev(0x55)};
		out_check = rev(0b00101001);
	}

	return test(uc_file, in, out_check);
}

bool test_xor() {
	if (party == BOB) std::cout << "Test XOR:" << std::endl;
	static const std::string uc_file = test_circuit_path + "xor_UC.spfe";

	std::vector<uint32_t> in(2);
	uint32_t out_check;
	if (party == BOB) {
		PRG().random_data(in.data(), in.size() * 4);
		out_check = in[0] ^ in[1];
	}

	return test(uc_file, in, out_check);
}

bool test_add() {
	if (party == BOB) std::cout << "Test ADD:" << std::endl;
	static const std::string uc_file = test_circuit_path + "addition_UC.spfe";

	std::vector<uint32_t> in(2);
	uint32_t out_check;
	if (party == BOB) {
		PRG().random_data(in.data(), in.size() * 4);
		out_check = in[0] + in[1];
	}

	return test(uc_file, in, out_check);
}

int main(int argc, char** argv) {
	parse_party_and_port(argv, &party, &port);
	io = new NetIO(party == ALICE ? nullptr : "127.0.0.1", port);

	emp::setup_semi_honest(io, party);

	test_simple();
	test_xor();
	test_add();

	finalize_semi_honest();
	delete io;

	return 0;
}
