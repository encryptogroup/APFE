#ifndef EMP_AG2PC_FPRE_H__
#define EMP_AG2PC_FPRE_H__

#include <emp-tool/emp-tool.h>
#include <emp-ot/emp-ot.h>
#include <emp-tool/io/io_channel.h>
#include <thread>
#include "emp-ag2pc/feq.h"
#include "emp-ag2pc/leaky_deltaot.h"
#include "emp-ag2pc/config.h"

namespace emp {
//#define __debug

class Fpre {
	public:
	ThreadPool *pool;
	const static int THDS = fpre_threads;
	int batch_size = 0, bucket_size = 0, size = 0;
	int party;
	block * keys = nullptr;
	bool * values = nullptr;
	PRG prg;
	PRP prp;
	PRP *prps;
	IOChannel* io[THDS];
	IOChannel* io2[THDS];

	LeakyDeltaOT* abit1[THDS], *abit2[THDS];
	block Delta;
	block ZDelta;
	block one;
	Feq* eq[THDS*2];
	block * MAC = nullptr, *KEY = nullptr;
	block * MAC_res = nullptr, *KEY_res = nullptr;
	block * pretable = nullptr;

	int permute_batch_size;

	int bandwidth();

	Fpre(IOChannel* in_io, int in_party, int bsize = 1000);
	void set_batch_size(int size);
	~Fpre();

	void refill();
	void generate(block * MAC, block * KEY, int length, int I);
	void check(block * MAC, block * KEY, int length, int I);
	block H2D(block a, block b, int I);
	block H2(block a, block b, int I);
	bool getL2SB(block b);
	void combine(block S, int I, block * MAC, block * KEY, int length, int bucket_size, block * MAC_res, block * KEY_res);

//for debug
	void check_correctness(block * MAC, block * KEY, int length);
};
}
#endif// FPRE_H__
