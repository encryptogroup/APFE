/**
 * Test the LowMC implementations (blockcipher, hash, ctr-mode)
 *
 * Test if the in-circuit LowMC implementations (LowMC_circuit, LowMCHash_circuit, LowMCCtr_circuit) match the local implementations (LowMC_local, LowMCHash_local, LowMCCtr_local).
 *
 * Using the PlainProt ProtocolExecution!
 */

#include "emp-tool/emp-tool.h"

using namespace emp;

/**
 * Test the LowMC-blockcipher implementation
 *
 * Runs both, the in-circuit (LowMC_circuit) and local (LowMC_local) block-cipher implementation for one random block and checks the outputs for equality. Only for one parameter-set (template parameters).
 */
void test_lowmc() {
	std::cout << "Test LowMC cipher... " << std::flush;

	std::vector<uint8_t> data(512/8);
	std::vector<uint8_t> key(256/8);

	PRG().random_data(data.data(), data.size());
	PRG().random_data(key.data(), key.size());

	// LOCAL
	std::vector<uint8_t> out(data.size());
	LowMC_local<66, 512, 256, 18>(key.data()).encrypt(data.data(), out.data());

	// CIRCUIT
	Integer Data(data.size()*8, data.data(), BOB);
	Integer Key(key.size()*8, key.data(), BOB);
	Integer Out(out.size()*8, 0, PUBLIC);

	LowMC_circuit<66, 512, 256, 18>(Key.bits).encrypt(Data.bits, Out.bits);

	std::vector<uint8_t> out_(out.size());
	Out.reveal<uint8_t>(out_.data());

	// COMPARE
	std::cout << (out == out_ ? "SUCCESS" : "FAILED") << std::endl;
}

/**
 * Test the LowMC-Hash implementation
 *
 * Runs both, the in-circuit (LowMCHash_circuit) and local (LowMCHash_local) Hash implementation for one random input and checks the outputs for equality.
 */
void test_hash() {
	std::cout << "Test LowMC-Hash... " << std::flush;

	std::vector<uint8_t> data(2000);
	PRG().random_data(data.data(), 2000);

	// LOCAL
	std::vector<uint8_t> out(32);
	LowMCHash_local().digest(data.data(), data.size(), out.data());

	// CIRCUIT
	Integer Data(data.size()*8, data.data(), BOB);
	Integer Out(256, 0, PUBLIC);
	LowMCHash_circuit().digest(Data.bits, Out.bits);

	std::vector<uint8_t> out_(out.size());
	Out.reveal<uint8_t>(out_.data());

	// COMPARE
	std::cout << (out == out_ ? "SUCCESS" : "FAILED") << std::endl;
}

/**
 * Test the LowMC-Ctr implementation
 *
 * Runs both, the in-circuit (LowMCCtr_circuit) and local (LowMCCtr_local) Ctr-Mode implementation for one random set of inputs (key, iv, data) and checks the outputs for equality.
 */
void test_ctr() {
	std::cout << "Test LowMC-CTR... " << std::flush;

	std::vector<uint8_t> key(128/8);
	std::vector<uint8_t> iv(1024/8);
	std::vector<uint8_t> data(2000);

	PRG().random_data(key.data(), key.size());
	PRG().random_data(iv.data(), iv.size());
	PRG().random_data(data.data(), data.size());

	// LOCAL
	std::vector<uint8_t> out(data.size());
	LowMCCtr_local<>(key.data()).encrypt(iv.data(), data.data(), data.size(), out.data());

	// CIRCUIT
	Integer Data(data.size()*8, data.data(), BOB);
	Integer Iv(iv.size()*8, iv.data(), PUBLIC);
	Integer Key(key.size()*8, key.data(), BOB);
	Integer Out(Data.size(), 0, PUBLIC);

	LowMCCtr_circuit<>(Key.bits).encrypt(Iv.bits, Data.bits, Out.bits);

	std::vector<uint8_t> out_c(out.size());
	Out.reveal<uint8_t>(out_c.data());

	// COMPARE
	std::cout << (out == out_c ? "SUCCESS" : "FAILED") << std::endl;
}

/**
 * Test exported Bristol-Format circuits for the LowMC cipher
 *
 * Runs both, the in-circuit (Bristol circuit) and local (LowMC_local) block-cipher implementation for one random block and checks the outputs for equality. It selects the circuit based on the provided (template) parameter set.
 */
template<size_t nrSBoxes, size_t blockSize, size_t keySize, size_t nrRounds>
void test_lowmc_bristol() {
	std::cout << "Test LowMC_" << std::to_string(keySize) << "-" << std::to_string(blockSize) << "... " << std::flush;

	std::vector<uint8_t> data(blockSize/8);
	std::vector<uint8_t> key(keySize/8);

	PRG().random_data(data.data(), data.size());
	PRG().random_data(key.data(), key.size());

	// LOCAL
	std::vector<uint8_t> out(data.size());
	LowMC_local<nrSBoxes, blockSize, keySize, nrRounds>(key.data()).encrypt(data.data(), out.data());

	// CIRCUIT
	std::vector<uint8_t> out_(out.size());
	{
		Integer Data(data.size()*8, data.data(), BOB);
		Integer Key(key.size()*8, key.data(), BOB);
		Integer Out(out.size()*8, 0, PUBLIC);

		std::string label = std::string(macro_xstr(EMP_CIRCUIT_PATH)) + "bristol_format/lowmc_" + std::to_string(keySize) + "-" + std::to_string(blockSize) + ".txt";
		BristolFormat bf(label.c_str());
		bf.compute(Out.bits.data(), Key.bits.data(), Data.bits.data());

		Out.reveal<uint8_t>(out_.data());
	}

	// BRISTOL
	std::vector<uint8_t> out__(out.size());
	{
		Integer Data(data.size()*8, data.data(), BOB);
		Integer Key(key.size()*8, key.data(), BOB);
		Integer Out(out.size()*8, 0, PUBLIC);

		LowMC_bristol<nrSBoxes, blockSize, keySize, nrRounds>(Key.bits).encrypt(Data.bits, Out.bits);

		Out.reveal<uint8_t>(out__.data());
	}

	// COMPARE
	std::cout << (out == out_ && out == out__ ? "SUCCESS" : "FAILED") << std::endl;
}

int main(int argc, char** argv) {
	setup_plain_prot(false, "");

	test_lowmc();
	test_hash();
	test_ctr();

	std::cout << "Bristol Format:" << std::endl;
	test_lowmc_bristol<49, 256, 80, 12>();
	test_lowmc_bristol<66, 512, 256, 18>();
	// test_lowmc_bristol<10, 1024, 128, 92>();

	finalize_plain_prot();
	return 0;
}
