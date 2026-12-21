/**
 * Test the Commitment implementations (SCAM and HashCommit based on AES and LowMC, and SHA3)
 *
 * Calculates a commitment and check if the local opening (open()) and the in-circuit opening (recalc()) succeed.
 *
 * Using the PlainProt ProtocolExecution!
 */

#include "emp-tool/emp-tool.h"
#include <cstdint>
#include <emp-tool/circuits/commitment_scheme.h>
#include <emp-tool/circuits/lowmc_ctr.h>
#include <emp-tool/circuits/sha3_256.h>
#include <vector>

using namespace emp;


bool test_commitment(CommitmentScheme* cs) {
	std::cout << "Test " << cs->getLabel() << "... " << std::flush;
	bool success = true;

	// secret
	std::vector<uint8_t> s(cs->secSize());
	PRG().random_data(s.data(), s.size());

	// message
	std::vector<uint8_t> m(100);
	PRG().random_data(m.data(), m.size());

	// LOCAL
	std::vector<uint8_t> c(cs->commSize(m.size()));
	cs->commit(s.data(), m, c);
	if (!cs->open(s.data(), m, c)) {
		success = false;
		std::cout << "local opening FAILED! ";
	}

	// IN CIRCUIT
	Integer M = Integer(m.size() * 8, m.data(), ALICE);
	Integer S = Integer(s.size() * 8, s.data(), ALICE);
	Integer C = Integer(c.size() * 8, 0, PUBLIC);

	cs->commit(S.bits, M.bits, C.bits);
	std::vector<uint8_t> c_(cs->commSize(m.size()));
	C.reveal<uint8_t>(c_.data(), PUBLIC);

	if (c != c_) {
		success = false;
		std::cout << "in-circuit opening failed!" << std::endl;
	}

	std::cout << (success ? "successful" : "") << std::endl;
	return success;
}

int main(int argc, char** argv) {
	setup_plain_prot(false, "");

	std::vector<CommitmentScheme*> comSchemes = {
		new SCAM<AESCtr, SHA3>(),
		new SCAM<LowMCCtr_fast, LowMCHash>(),
		new SCAM<LowMCCtr_small, LowMCHash>(),
		new HashCommitment<SHA3>(),
		new HashCommitment<LowMCHash>(),
	};

	for (auto& cs : comSchemes) {
		test_commitment(cs);
		delete cs;
	}

	finalize_plain_prot();
	return 0;
}
