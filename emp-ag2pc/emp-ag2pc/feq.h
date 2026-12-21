#ifndef EMP_AG2PC_FEQ_H__
#define EMP_AG2PC_FEQ_H__

#include <emp-tool/emp-tool.h>

namespace emp {

class Feq { public:
	Hash h;
	IOChannel* io = nullptr;
	int party;

	Feq(IOChannel* io, int party);
	void add_block(const block & in);
	void add_data(const void * data, int len);
	void dgst(char * dgst);
	bool compare();
};

}
#endif// FEQ_H__
