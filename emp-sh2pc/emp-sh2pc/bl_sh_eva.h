#ifndef EMP_BASELINE_SEMIHONEST_EVA_H__
#define EMP_BASELINE_SEMIHONEST_EVA_H__

#include "emp-sh2pc/sh_party.h"

namespace emp {

class BaselineSemiHonestEva: public SemiHonestParty {
	public:
	HalfGateEva* gc;
	PRG prg;

	BaselineSemiHonestEva(IOChannel* io, HalfGateEva* gc);

	void refill();

	void feed(block * label, int party, const bool* b, int length) override;
	void reveal(bool * b, int party, const block * label, int length) override;
};
}

#endif // EMP_BASELINE_SEMIHONEST_EVA_H__
