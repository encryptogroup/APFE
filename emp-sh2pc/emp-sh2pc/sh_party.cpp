#include "sh_party.h"

using namespace emp;

SemiHonestParty::SemiHonestParty(IOChannel* io, int party) : ProtocolExecution(party) {
	this->io = io;
	ot = new IKNP(io);
	buf = new block[batch_size];
	buff = new bool[batch_size];
}

SemiHonestParty::~SemiHonestParty() {
	delete[] buf;
	delete[] buff;
	delete ot;
}

void SemiHonestParty::set_batch_size(int size) {
	delete[] buf;
	delete[] buff;
	batch_size = size;
	buf = new block[batch_size];
	buff = new bool[batch_size];
}
