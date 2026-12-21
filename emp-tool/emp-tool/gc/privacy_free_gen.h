#ifndef EMP_PRIVACY_FREE_GEN_H__
#define EMP_PRIVACY_FREE_GEN_H__

#include "emp-tool/execution/circuit_execution.h"
#include "emp-tool/io/io_channel.h"
#include "emp-tool/utils/utils.h"
#include "emp-tool/utils/prp.h"
#include <iostream>

namespace emp {

block privacy_free_garble(block LA0, block A1,
		block LB0, block B1, block delta, block *table,
		uint64_t idx, const AES_KEY *key);

class PrivacyFreeGen: public CircuitExecution{
	private:
	block delta;
	PRP prp;
	IOChannel* io;
	block constant[2];
	int64_t gid = 0;

	public:
	PrivacyFreeGen(IOChannel* io);

	bool is_public(const block & b, int party);
	bool isDelta(const block & b);
	void set_delta(const block &_delta);

	block public_label(bool b) override;
	block and_gate(const block& a, const block& b) override;
	block xor_gate(const block&a, const block& b) override;
	block not_gate(const block& a) override;
	uint64_t num_and() override;
};
}
#endif// PRIVACY_FREE_GEN_H__
