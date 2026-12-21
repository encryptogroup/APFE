#ifndef EMP_PLAIN_ENV_H__
#define EMP_PLAIN_ENV_H__

#include "emp-tool/emp-tool.h"
#include <iostream>
#include <fstream>

namespace emp {
class PlainProt: public ProtocolExecution {
	private:
	int64_t n1 = 0, n2 = 0, n3 = 0;

	bool print;
	string filename;
	PlainCircExec* cast_circ_exec;

	public:
	std::vector<int64_t>output_vec;

	public:
	PlainProt(bool _print, string _filename);
	void finalize() override;
	void feed(block * label, int party, const bool* b, int length) override;
	void reveal(bool* b, int party, const block * label, int length) override;

};

void setup_plain_prot(bool print, string filename);
void finalize_plain_prot();

}
#endif
