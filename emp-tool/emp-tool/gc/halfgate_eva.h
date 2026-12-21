#ifndef EMP_HALFGATE_EVA_H__
#define EMP_HALFGATE_EVA_H__

#include "emp-tool/execution/circuit_execution.h"
#include "emp-tool/io/io_channel.h"

#include "emp-tool/utils/utils.h"
#include "emp-tool/utils/mitccrh.h"
#include <emp-tool/utils/constants.h>
#include <iostream>


namespace emp {

block halfgates_eval(block A, block B, const block *table, MITCCRH<8> *mitccrh);

class HalfGateEva: public CircuitExecution {
	private:
	IOChannel* io;
	block constant[2];
	MITCCRH<8> mitccrh;

	public:
	HalfGateEva(IOChannel* io);

	void set_delta();
	block public_label(bool b) override;
	uint64_t num_and() override;

	block and_gate(const block& a, const block& b) override;
	block and_gate(const block& label, const bool plain) override;
	block xor_gate(const block& a, const block& b) override;
	block not_gate(const block&a) override;
};
}
#endif// HALFGATE_EVA_H__
