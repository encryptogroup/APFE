#include "helper.h"

emp::block emp::coin_tossing(PRG prg, IOChannel* io, int party) {
	block S, S2;
	char dgst[Hash::DIGEST_SIZE];
	prg.random_block(&S, 1);
	if(party == ALICE) {
		Hash::hash_once(dgst, &S, sizeof(block));
		io->send_data(dgst, Hash::DIGEST_SIZE);
		io->recv_block(&S2, 1);
		io->send_block(&S, 1);
	} else {
		char dgst2[Hash::DIGEST_SIZE];
		io->recv_data(dgst2, Hash::DIGEST_SIZE);
		io->send_block(&S, 1);
		io->recv_block(&S2, 1);
		Hash::hash_once(dgst, &S2, sizeof(block));
		if (memcmp(dgst, dgst2, Hash::DIGEST_SIZE)!= 0)
			error("cheat CT!");
	}
	io->flush();
	return S ^ S2;
}
