#ifndef EMP_PRINT_ENV_H__
#define EMP_PRINT_ENV_H__

#include "emp-tool/emp-tool.h"
#include <iostream>
#include <fstream>

namespace emp {
class PrintProt : public ProtocolExecution {
	private:
	int64_t n_input1 = 0;
	int64_t n_input2 = 0;
	int64_t n_output = 0;
	std::vector<uint64_t>output_wids;

	string filename;
	PrintCircExec* cast_circ_exec;


	public:
	PrintProt(string filename);
	void finalize() override;
	void feed(block * label, int party, const bool* b, int length) override;
	void reveal(bool* b, int party, const block * label, int length) override;

};

void setup_print_prot(string filename);
void finalize_print_prot();

}
#endif
