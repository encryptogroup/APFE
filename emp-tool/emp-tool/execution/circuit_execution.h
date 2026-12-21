#ifndef EMP_CIRCUIT_EXECUTION_H__
#define EMP_CIRCUIT_EXECUTION_H__


#include "emp-tool/utils/block.h"
#include "emp-tool/utils/constants.h"

#include <array>
#include <emp-tool/execution/protocol_execution.h>
#include <thread>

namespace emp {

/* Circuit Pipelining
 * [REF] Implementation of "Faster Secure Two-Party Computation Using Garbled Circuit"
 * https://www.usenix.org/legacy/event/sec11/tech/full_papers/Huang.pdf
 */
class CircuitExecution {
	private:
	static CircuitExecution* ce;

	public:
	/**
	 * Get the currently set CircuitExecution instance
	 *
	 * If there was no CircuitExecution set (@see setCircExec) or if it was unset (@see unsetCircExec), a nullptr will be returned
	 *
	 * @return the current CircuitExecution (or nullptr)
	 */
	static CircuitExecution* getCircExec();

	/**
	 * Set the CircuiteExecution instance to be (globally) used
	 *
	 * @param circ_exec	the object to be set
	 */
	static void setCircExec(CircuitExecution* circ_exec);

	/**
	 * Unset the CircuitExecution instance
	 *
	 * @return	the instance that was set before
	 */
	static CircuitExecution* unsetCircExec();


// #ifndef THREADING
// 	static CircuitExecution * circ_exec;
// #else
// 	static __thread CircuitExecution * circ_exec;
// #endif
	virtual block and_gate(const block& in1, const block& in2) = 0;

	/**
	 * Execute an AND-gate for which one of the input is an input of the garblind party.
	 *
	 * The Garbler knows its input in plain and does not share it to the Evaluator.
	 *
	 * @param label	first input, given as wire label
	 * @param plain	second input, given as plain value (only relevant if called by the garbling party)
	 * @return		the wire label of the output
	 */
	virtual block and_gate(const block& label, const bool plain = false) {assert(false); return zero_block;};
	virtual block xor_gate(const block&in1, const block&in2) = 0;
	virtual block not_gate(const block& in1) = 0;
	virtual block public_label(bool b) = 0;
	virtual uint64_t num_and() {
		return -1;
	}

	// Y gates
	block y_gate(const block& prog, const block& in1, const block& in2);
	block y_gate(bool prog, const block& in1, const block& in2);
	block y_gate(const block& prog, bool in1, bool in2, const block& in2_share);
	block y_gate(const block& prog, bool in1, bool in2);

	// X gates
	void x_gate(const block& prog, const block& in1, const block& in2, block& out1, block& out2);
	void x_gate(bool prog, const block& in1, const block& in2, block& out1, block& out2);

	// U gates
	block u_gate(const std::array<block, 4>& prog, const block& in1, const block& in2);
	block u_gate(const std::array<bool, 4>& prog, const block& in1, const block& in2);
	block u_gate(const std::array<bool, 4>& prog, const std::array<block, 4>& prog_shares, const block& in1, const block& in2);

	virtual ~CircuitExecution (){ }
};

enum RTCktOpt{on, off};
}
#endif
