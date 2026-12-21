#ifndef EMP_PRIVACY_FREE_EVA_H__
#define EMP_PRIVACY_FREE_EVA_H__

#include "emp-tool/execution/circuit_execution.h"
#include "emp-tool/io/io_channel.h"
#include "emp-tool/utils/block.h"
#include "emp-tool/utils/prp.h"
#include <iostream>
namespace emp {

block privacy_free_eval(block A, block B, const block &table, uint64_t idx, const AES_KEY *key);

class PrivacyFreeEva:public CircuitExecution{
	private:
	PRP prp;
	IOChannel* io;
	block constant[2];
	int64_t gid = 0;

	public:
	PrivacyFreeEva(IOChannel* io);

	void set_delta();
	bool is_public(const block & b, int party);

	block public_label(bool b) override;
	block and_gate(const block& a, const block& b) override;
	block xor_gate(const block& a, const block& b) override;
	block not_gate(const block& a) override;
	uint64_t num_and() override;
};
}
#endif// PRIVACY_FREE_EVA_H__
