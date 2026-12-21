#include "feq.h"

using namespace emp;

Feq::Feq(IOChannel* io, int party) {
	this->io = io;
	this->party = party;
}

void Feq::add_block(const block & in) {
	h.put(&in, sizeof(block));
}

void Feq::add_data(const void * data, int len) {
	h.put(data, len);
}

void Feq::dgst(char * dgst) {
	h.digest(dgst);
}

bool Feq::compare() {
	char AR[Hash::DIGEST_SIZE+16];
	char dgst[Hash::DIGEST_SIZE];
	h.digest(AR);
	if(party == ALICE) {
		PRG prg;
		prg.random_data(AR+Hash::DIGEST_SIZE, 16);
		Hash::hash_once(dgst, AR, Hash::DIGEST_SIZE+16);
		io->send_data(dgst, Hash::DIGEST_SIZE);
		io->recv_data(dgst, Hash::DIGEST_SIZE);
		io->send_data(AR+Hash::DIGEST_SIZE, 16);
	} else {
		io->recv_data(dgst, Hash::DIGEST_SIZE);
		io->send_data(AR, Hash::DIGEST_SIZE);
		io->recv_data(AR+Hash::DIGEST_SIZE, 16);
		Hash::hash_once(AR, AR, Hash::DIGEST_SIZE+16);
	}
	io->flush();
	return memcmp(dgst, AR, Hash::DIGEST_SIZE)==0;
}
