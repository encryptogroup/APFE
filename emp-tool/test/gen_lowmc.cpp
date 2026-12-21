/**
 * Generate Bristol-Format circuit files for the LowMC block-cipher for a given parameter set.
 *
 * The instantiation is either taken from the corresponding files/lowmc_instantiations/lowmc_<keySize>-<blockSize>.txt file (if this file exists) or gets freshly sampled (otherwise).
 * Note: the instantiation file is only labeled by the key- and block-size. The nrSBoxes and nrRounds are set implicitly. If you wish to select them differently, you would need to delete or rename those files (s.t. they not get found).
 */

#include "emp-tool/emp-tool.h"

using namespace emp;

/**
 * Generate one circuit containing the keyschedule and one blockcipher evaluation
 *
 * The key is defined as ALICE's input, the plaintext block as BOB's input.
 *
 * @param label	file-prefix for the output file (gest appended by ".txt")
 */
template<size_t nrSBoxes, size_t blockSize, size_t keySize, size_t nrRounds>
void gen_combined(std::string label) {
	std::cout << "    combined... " << std::flush;
	setup_plain_prot(true, label + ".txt");

	Integer Key(keySize, 0, ALICE);
	Integer Data(blockSize, 0, BOB);
	LowMC_circuit<nrSBoxes, blockSize, keySize, nrRounds> lmc(Key.bits);
	lmc.encrypt(Data.bits.data());
	Data.reveal<string>();

	finalize_plain_prot ();
	std::cout << "DONE" << std::endl;
}

/**
 * Generate one circuit containing the keyschedule only
 *
 * The key is defined as ALICE's input.
 *
 * @param label	file-prefix for the output file (gest appended by "_keyschedule.txt")
 */
template<size_t nrSBoxes, size_t blockSize, size_t keySize, size_t nrRounds>
void gen_keyschedule(std::string label) {
	std::cout << "    keyschedule only... " << std::flush;
	setup_plain_prot(true, label + "_keyschedule.txt");

	Integer Key(keySize, 0, ALICE);
	LowMC_circuit<nrSBoxes, blockSize, keySize, nrRounds> lmc(Key.bits);

	bool* rkeys = new bool[blockSize];
	const auto& rk = lmc.getRoundKeys();
	for (size_t r = 0; r < nrRounds + 1; ++r) {
		ProtocolExecution::getProtExec()->reveal(rkeys, PUBLIC, (block*)rk[r].data(), blockSize);
	}
	delete[] rkeys;

	finalize_plain_prot();
	std::cout << "DONE" << std::endl;
}

/**
 * Generate one circuit containing one blockcipher evaluation only (excluding keyschedule)
 *
 * The roundkeys are defined as ALICE's input, the plaintext block as BOB's input.
 *
 * @param label	file-prefix for the output file (gest appended by ".txt")
 */
template<size_t nrSBoxes, size_t blockSize, size_t keySize, size_t nrRounds>
void gen_blockcipher(std::string label) {
	std::cout << "    blockcipher only... " << std::flush;
	setup_plain_prot(true, label + "_blockcipher.txt");

	LowMC_local<nrSBoxes, blockSize, keySize, nrRounds> lmc_loc(nullptr); // local keyschedule
	LowMC_circuit<nrSBoxes, blockSize, keySize, nrRounds>lmc(lmc_loc, ALICE); // use local roundkeys as ALICE's input
	Integer Data(blockSize, 0, BOB);
	lmc.encrypt(Data.bits.data());
	Data.reveal<string>();

	finalize_plain_prot();
	std::cout << "DONE" << std::endl;
}

template<size_t nrSBoxes, size_t blockSize, size_t keySize, size_t nrRounds>
void gen_lowmc() {
	std::string label = "lowmc_" + std::to_string(keySize) + "-" + std::to_string(blockSize);
	std::cout << "generating " << label << ":" << std::endl;

	gen_combined<nrSBoxes, blockSize, keySize, nrRounds>(label);
	gen_keyschedule<nrSBoxes, blockSize, keySize, nrRounds>(label);
	gen_blockcipher<nrSBoxes, blockSize, keySize, nrRounds>(label);
}

int main(int argc, char** argv) {
	gen_lowmc<49, 256, 80, 12>();
	gen_lowmc<66, 512, 256, 18>();
	gen_lowmc<10, 1024, 128, 92>();
}
