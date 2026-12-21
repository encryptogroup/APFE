#ifndef EMP_HALFGATE_GEN_H__
#define EMP_HALFGATE_GEN_H__

#include "emp-tool/execution/circuit_execution.h"
#include "emp-tool/io/io_channel.h"
#include "emp-tool/utils/utils.h"
#include "emp-tool/utils/mitccrh.h"
#include <iostream>

namespace emp {

/*
 * The half-gate garbling scheme, with improved hashing
 * [REF] Implementation of "Two Halves Make a Whole"
 * https://eprint.iacr.org/2014/756.pdf
 */
block halfgates_garble(block LA0, block A1, block LB0, block B1, block delta, block *table, MITCCRH<8> *mitccrh);

class HalfGateGen: public CircuitExecution {
	private:
	IOChannel* io;
	block constant[2];
	MITCCRH<8> mitccrh;

	public:
	block delta;

	HalfGateGen(IOChannel* io);
	void set_delta(const block & _delta);
	block public_label(bool b) override;
	block and_gate(const block& a, const block& b) override;
	block and_gate(const block& label, const bool plain) override;
	block xor_gate(const block&a, const block& b) override;
	block not_gate(const block&a) override;
	uint64_t num_and() override;
};
}
#endif// HALFGATE_GEN_H__
