#include "leaky_deltaot.h"

using namespace emp;

LeakyDeltaOT::LeakyDeltaOT(IOChannel* io): IKNP(io, false){
}

void LeakyDeltaOT::send_dot(block * data, int length) {
	this->send_cot(data, length);
	this->io->flush();
	block one = makeBlock(0xFFFFFFFFFFFFFFFF, 0xFFFFFFFFFFFFFFFE);
	for (int i = 0; i < length; ++i) {
		data[i] = data[i] & one;
	}
}

void LeakyDeltaOT::recv_dot(block* data, int length) {
	bool * b = new bool[length];
	this->prg.random_bool(b, length);
	this->recv_cot(data, b, length);
	this->io->flush();

	block ch[2];
	ch[0] = zero_block;
	ch[1] = makeBlock(0, 1);
	block one = makeBlock(0xFFFFFFFFFFFFFFFF, 0xFFFFFFFFFFFFFFFE);
	for (int i = 0; i < length; ++i) {
		data[i] = (data[i] & one) ^ ch[b[i]];
	}
	delete[] b;
}
