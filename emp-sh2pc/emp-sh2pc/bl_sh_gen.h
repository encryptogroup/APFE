#ifndef EMP_BASELINE_SEMIHONEST_GEN_H__
#define EMP_BASELINE_SEMIHONEST_GEN_H__

#include "sh_party.h"

namespace emp {

class BaselineSemiHonestGen: public SemiHonestParty {
	public:
	HalfGateGen* gc;

	BaselineSemiHonestGen(IOChannel*io, HalfGateGen* gc);

	void refill();

	void feed(block * label, int party, const bool* b, int length) override;
	void reveal(bool* b, int party, const block * label, int length) override;
}; // class BaselineSemiHonestGen

} // namespace emp

#endif // EMP_BASELINE_SEMIHONEST_GEN_H__
