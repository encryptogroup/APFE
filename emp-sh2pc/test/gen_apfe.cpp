/**
 * Generate Bristol-Format circuit files for Authenticated Private Function Evaluation (APFE) for various instantiations.
 */

#include "emp-tool/emp-tool.h"
#include <cstdint>
#include <string>
#include <vector>

using namespace emp;

static const std::string uc_dir = std::string(macro_xstr(EMP_CIRCUIT_PATH)) + "fluent_format/";

void gen_apfe_uc(CommitmentScheme* cs, const std::string& uc_file) {
	// read input files
	FluentFormat fluentformat(uc_dir + uc_file);
	auto circ = static_cast<const FluentFormat*>(&fluentformat);

	// setup inputs
	size_t in1_bytes = std::ceil(circ->input1Size() / 8.0);
	std::vector<uint8_t> secret(cs->secSize());
	std::vector<uint8_t> comm(cs->commSize(in1_bytes));
	std::vector<uint8_t> commRecalc(comm.size());

	std::string file_name = "APFE_" + cs->getLabel() + "__" + uc_file + ".txt";
	std::cout << "writing circuit file: " << file_name << std::flush;

	setup_print_prot(file_name);

	// INPUT
	Integer out(circ->outputSize(), 0, PUBLIC); // UC output
	Integer com(commRecalc.size() * 8, 0, PUBLIC); // commitment output

	Integer pf = Integer(in1_bytes * 8, 0, ALICE);
	Integer sec(secret.size() * 8, 0, ALICE);

	Integer x(circ->input2Size(), 0, BOB); // client input

	// COMPUTATION
	cs->commit(sec.bits, pf.bits, com.bits);
	circ->compute(
		(block*)out.bits.data(),
		(block*)pf.bits.data(),
		(block*)x.bits.data()
	);

	// OUTPUT
	std::vector<uint8_t> com_out(commRecalc.size());
	com.reveal<uint8_t>(comm.data(), BOB);

	std::vector<uint8_t> rev_out(std::ceil(circ->outputSize() / 8.0));
	out.reveal<uint8_t>(rev_out.data(), PUBLIC);

	finalize_print_prot();

	std::cout << " DONE" << std::endl;
}


int main(int argc, char** argv) {
	assert(argc > 1);
	std::string uc = std::string(argv[1]);

	std::vector<CommitmentScheme*> ComSchemes = {
		new HashCommitment<SHA3>(),
		new HashCommitment<LowMCHash>(),
		new SCAM<AESCtr, SHA3>(),
		new SCAM<LowMCCtr_small, LowMCHash>(),
		new SCAM<LowMCCtr_fast, LowMCHash>()
	};

	for (auto& cs : ComSchemes) {
		gen_apfe_uc(cs, uc);
		delete cs;
	}
}
