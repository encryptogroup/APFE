/**
 * Test the FluentFormat Circuit for Universal Circuits
 *
 * Evalute three example circuits (from emp-tool/circuits/files/fluent_format), each of them three times:
 * 1. plain evaluation (using FluentFormat::compute_plain)
 * 2. garbled evaluation (using FluentFormat::compute)
 * 3. optmized evaluation (using FluentFormat::compute_optimized)
 *
 * For the online evaluations, the PlainProt ProtoclExecution is used!
 */

#include "emp-tool/emp-tool.h"

#include <iostream>
#include <string>
#include <vector>

using namespace emp;

static const std::string test_circuit_path = std::string(macro_xstr(EMP_CIRCUIT_PATH)) + "fluent_format/";

template<typename T>
bool test(const std::string& uc_file, const std::vector<T>& in, const T& out_check) {
	bool success = true;

	// SETUP
	FluentFormat c(uc_file);
	bool prog[c.input1Size()];
	FluentFormat::read_programming_file(uc_file + ".prog", prog);
	T out;

	// PLAIN EVALUATION
	c.compute_plain(&out, prog, in.data());
	if (out != out_check) {
		success = false;
		std::cout << "plain evaluation failed! ";
	}

	// GARBLED EVALUATION
	Integer Prog(prog, c.input1Size(), ALICE);
	Integer In(c.input2Size(), in.data(), BOB);
	Integer Out(c.outputSize(), 0, PUBLIC);

	c.compute(
		(block*)Out.bits.data(),
		(block*)Prog.bits.data(),
		(block*)In.bits.data()
	);

	Out.reveal<T>(&out, PUBLIC);
	if (out != out_check) {
		success = false;
		std::cout << "garbled evaluation failed!";
	}

	// OPTIMIZED EVALUATION
	c.compute_optimized(
		(block*)Out.bits.data(),
		prog,
		(block*)In.bits.data(),
		(block*)Prog.bits.data()
	);

	Out.reveal<T>(&out, PUBLIC);
	if (out != out_check) {
		success = false;
		std::cout << "optimized evaluation failed!";
	}

	// OUTPUT
	std::cout << (success ? "successful" : "") << std::endl;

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
	std::cout << "TEST SIMPLE... ";
	static const std::string uc_file = test_circuit_path + "simple_UC.spfe";

	std::vector<uint8_t> in = {rev(0xff), rev(0x55)};
	uint8_t out_check = rev(0b00101001);

	return test(uc_file, in, out_check);
}

bool test_xor() {
	std::cout << "TEST XOR... ";
	static const std::string uc_file = test_circuit_path + "xor_UC.spfe";

	std::vector<uint32_t> in(2);
	PRG().random_data(in.data(), in.size() * sizeof(uint32_t));
	uint32_t out_check = in[0] ^ in[1];

	return test(uc_file, in, out_check);
}

bool test_add() {
	std::cout << "TEST ADD... ";
	static const std::string uc_file = test_circuit_path + "addition_UC.spfe";

	std::vector<uint32_t> in(2);
	PRG().random_data(in.data(), in.size() * sizeof(uint32_t));
	uint32_t out_check = in[0] + in[1];

	return test(uc_file, in, out_check);
}

int main(int argc, char** argv) {
	setup_plain_prot(false, "");

	test_simple();
	test_xor();
	test_add();

	finalize_plain_prot();
	return 0;
}
