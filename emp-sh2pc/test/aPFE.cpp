#include "emp-sh2pc/auth2pc.h"
#include "emp-tool/emp-tool.h"
#include <cstdint>
#include <emp-sh2pc/authPFE.h>
#include <iomanip>
#include <vector>


static const std::string test_circuit_path = std::string(macro_xstr(EMP_CIRCUIT_PATH)) + "fluent_format/";

int port, party;

using namespace emp;

NetIO* io = nullptr;

Authenticated2PC* auth2pc;
AuthenticatedPFE* authPFE;

template <typename T>
void test(const std::string& uc_file, const std::vector<T>& in, const T& out_check) {
	// SETUP
	string prog_file = uc_file + ".prog";
	T out;

	// NORMAL EVALUATION
	std::cout << "NORMAL...    ";
	io->resetRxTxCount();
	auto start = clock_start();

	bool success = auth2pc->eval_uc(uc_file, prog_file, in.data(), &out);

	std::cout << time_from(start) << " " << party << " " << (success ? "success" : "failed");
	std::cout << " (sent " << io->getTxCount() << " B)";
	if (party == BOB) {
		std::cout << ((out == out_check) ? " match" : " mismatch");
	}
	std::cout << std::endl;

	// OPTIMIZED EVALUATION
	std::cout << "OPTIMIZED... ";
	int tx = io->getTxCount();
	io->resetRxTxCount();
	start = clock_start();

	success = authPFE->eval_uc(uc_file, prog_file, in.data(), &out);

	int tx_diff = io->getTxCount() - tx;
	double tx_rel = (tx_diff * 1.0 / tx) * 100;
	std::cout << time_from(start) << " " << party << " " << (success ? "success" : "failed");
	std::cout << " (sent " << io->getTxCount() << " B; " << ((tx_diff >= 0) ? "+" : "") << tx_diff << " B = " << std::setprecision(2) << tx_rel << "%)";
	if (party == BOB) {
		std::cout << ((out == out_check) ? " match" : " mismatch");
	}
	std::cout << std::endl;
}

uint8_t rev(uint8_t in) {
	uint8_t ret = 0;
	uint8_t c1 = 1;
	for (int i = 0; i < 8; ++i) {
		ret |= ((c1 & (in >> i)) << (7-i));
	}
	return ret;
}

void test_simple() {
	std::cout << "Test SIMPLE:" << std::endl;
	static const string uc_file = test_circuit_path + "simple_UC.spfe";

	std::vector<uint8_t> in(2);
	uint8_t out_check = 0;
	if (party == BOB) {
		in = {rev(0xff), rev(0x55)};
		out_check = rev(0b00101001);
	}

	test(uc_file, in, out_check);
}

void test_xor() {
	std::cout << "Test XOR:" << std::endl;
	static const string uc_file = test_circuit_path + "xor_UC.spfe";

	std::vector<uint32_t> in(2);
	uint32_t out_check;
	if (party == BOB) {
		PRG().random_data(in.data(), in.size() * 4);
		out_check = in[0] ^ in[1];
	}

	test(uc_file, in, out_check);
}

void test_add() {
	std::cout << "Test ADD:" << std::endl;
	static const string uc_file = test_circuit_path + "addition_UC.spfe";

	std::vector<uint32_t> in(2);
	uint32_t out_check;
	if (party == BOB) {
		PRG().random_data(in.data(), in.size() * 4);
		out_check = in[0] + in[1];
	}

	test(uc_file, in, out_check);
}

int main(int argc, char** argv) {
	parse_party_and_port(argv, &party, &port);
	io = new NetIO(party == ALICE ? nullptr : "127.0.0.1", port);
	auth2pc = new emp::Authenticated2PC(io, party);
	authPFE = new emp::AuthenticatedPFE(io, party, new SCAM<AESCtr, SHA3>());

	test_simple();
	test_xor();
	test_add();

	delete io;

	return 0;
}
