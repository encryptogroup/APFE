#ifndef EMP_SH_PARTY_H__
#define EMP_SH_PARTY_H__
#include "emp-tool/emp-tool.h"
#include "emp-ot/emp-ot.h"

namespace emp {

class SemiHonestParty: public ProtocolExecution {
	protected:
	IKNP* ot = nullptr;
	IOChannel* io = nullptr;
	PRG shared_prg;

	block * buf = nullptr;
	bool * buff = nullptr;
	int top = 0;
	int batch_size = 1024*16;

	public:
	SemiHonestParty(IOChannel* io, int party);
	virtual ~SemiHonestParty();

	void set_batch_size(int size);
};
}
#endif
