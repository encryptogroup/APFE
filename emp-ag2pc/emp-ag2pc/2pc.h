#ifndef EMP_AG2PC_2PC_H__
#define EMP_AG2PC_2PC_H__

#include <emp-tool/emp-tool.h>
#include "emp-ag2pc/fpre.h"

namespace emp {

class C2PC { public:
	const static int SSP = 5;//5*8 in fact...
	const block MASK = makeBlock(0x0ULL, 0xFFFFFULL);
	Fpre* fpre = nullptr;
	block * mac = nullptr;
	block * key = nullptr;

	block * preprocess_mac = nullptr;
	block * preprocess_key = nullptr;

	block * sigma_mac = nullptr;
	block * sigma_key = nullptr;

	block * labels = nullptr;

	bool * mask = nullptr;
	BristolFormat * cf;
	IOChannel* io;
	int num_ands = 0;
	int party, total_pre;

	PRG prg;
	PRP prp;
	block (* GT)[4][2] = nullptr;
	block (* GTK)[4] = nullptr;
	block (* GTM)[4] = nullptr;

	//not allocation
	block * ANDS_mac = nullptr;
	block * ANDS_key = nullptr;


	C2PC(IOChannel* io, int party, BristolFormat * cf);
	~C2PC();

	void function_independent();
	void function_dependent();

	void online (const bool * input, bool * output, bool alice_output = false);

	void check(block * MAC, block * KEY, bool * r, size_t length = 1);
	void check2(block & MAC, block & KEY);
	void Hash(block H[4][2], const block & a, const block & b, uint64_t i);
	void Hash(block H[2], block a, block b, uint64_t i, uint64_t row);
	bool logic_xor(bool a, bool b);
};
}
#endif// C2PC_H__
