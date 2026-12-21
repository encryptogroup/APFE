#ifndef EMP_SEMIHONEST_GEN_H__
#define EMP_SEMIHONEST_GEN_H__

#include "sh_party.h"

namespace emp {

class SemiHonestGen: public SemiHonestParty {
	private:
	public:
	HalfGateGen* gc;

	SemiHonestGen(IOChannel*io, HalfGateGen* gc);

	void refill();

	void feed(block * label, int party, const bool* b, int length) override;
	void reveal(bool* b, int party, const block * label, int length) override;
};
}

#endif // EMP_SEMIHONEST_GEN_H__
