#include "bl_sh_eva.h"

using namespace emp;

BaselineSemiHonestEva::BaselineSemiHonestEva(IOChannel* io, HalfGateEva* gc): SemiHonestParty(io, BOB) {
	this->gc = gc;
	this->ot->setup_recv();
	//block seed; this->io->recv_block(&seed, 1);
	//this->shared_prg.reseed(&seed);
	refill();
}

void BaselineSemiHonestEva::refill() {
	prg.random_bool(this->buff, this->batch_size);
	this->ot->recv_cot(this->buf, this->buff, this->batch_size);
	this->top = 0;
}

void BaselineSemiHonestEva::feed(block * label, int party, const bool* b, int length) {
	if(party == ALICE) {
		this->io->recv_block(label, length);
	} else {
		if (length > this->batch_size) {
			this->ot->recv_cot(label, b, length);
		} else {
			bool * tmp = new bool[length];
			if(length > this->batch_size - this->top) {
				memcpy(label, this->buf + this->top, (this->batch_size-this->top)*sizeof(block));
				memcpy(tmp, this->buff + this->top, (this->batch_size-this->top));
				int filled = this->batch_size - this->top;
				refill();
				memcpy(label+filled, this->buf, (length - filled)*sizeof(block));
				memcpy(tmp+ filled, this->buff, length - filled);
				this->top = length - filled;
			} else {
				memcpy(label, this->buf+this->top, length*sizeof(block));
				memcpy(tmp, this->buff+this->top, length);
				this->top+=length;
			}

			for(int i = 0; i < length; ++i)
				tmp[i] = (tmp[i] != b[i]);
			this->io->send_data(tmp, length);

			delete[] tmp;
		}
	}
}

void BaselineSemiHonestEva::reveal(bool * b, int party, const block * label, int length) {
	if (party == XOR) {
		for (int i = 0; i < length; ++i)
			b[i] = getLSB(label[i]);
		return;
	}
	for (int i = 0; i < length; ++i) {
		bool lsb = getLSB(label[i]), tmp;
		if (party == BOB or party == PUBLIC) {
			this->io->recv_data(&tmp, 1);
			b[i] = (tmp != lsb);
		} else if (party == ALICE) {
			this->io->send_data(&lsb, 1);
			b[i] = false;
		}
	}
	if(party == PUBLIC)
		this->io->send_data(b, length);
}
