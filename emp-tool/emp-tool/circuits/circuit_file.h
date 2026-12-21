#ifndef EMP_CIRCUIT_FILE_H__
#define EMP_CIRCUIT_FILE_H__

#include "emp-tool/execution/circuit_execution.h"
#include "emp-tool/execution/protocol_execution.h"
#include "emp-tool/utils/block.h"

namespace emp {
#define AND_GATE 0
#define XOR_GATE 1
#define NOT_GATE 2

template<typename T>
void execute_circuit(block * wires, const T * gates, size_t num_gate) {
	for(size_t i = 0; i < num_gate; ++i) {
		if(gates[4*i+3] == AND_GATE) {
			wires[gates[4*i+2]] = CircuitExecution::getCircExec()->and_gate(wires[gates[4*i]], wires[gates[4*i+1]]);
		}
		else if (gates[4*i+3] == XOR_GATE) {
			wires[gates[4*i+2]] = CircuitExecution::getCircExec()->xor_gate(wires[gates[4*i]], wires[gates[4*i+1]]);
		}
		else if (gates[4*i+3] == NOT_GATE) {
			wires[gates[4*i+2]] = CircuitExecution::getCircExec()->not_gate(wires[gates[4*i]]);
		} else {
			block tmp = CircuitExecution::getCircExec()->xor_gate(wires[gates[4*i]],  wires[gates[4*i+1]]);
			block tmp2 = CircuitExecution::getCircExec()->and_gate(wires[gates[4*i]], wires[gates[4*i+1]]);
			wires[gates[4*i+2]] = CircuitExecution::getCircExec()->xor_gate(tmp, tmp2);
		}
	}
}

class Circuit {
	protected:
	size_t n_gates, n_wires, n_inputs1, n_inputs2, n_outputs;

	public:
	virtual void compute(block * out, const block * in1, const block * in2) const = 0;

	/*
	 * @return	number of gates in the circuit
	 */
	size_t gateSize() const {
		return n_gates;
	}

	/*
	 * @return	number of wires in the circuit
	 */
	size_t wireSize() const {
		return n_wires;
	}

	/**
	 * @return	number of bits for the first input to the circuit
	 */
	size_t input1Size() const {
		return n_inputs1;
	}

	/**
	 * @return	number of bits for the second input to the circuit
	 */
	size_t input2Size() const {
		return n_inputs2;
	}

	/**
	 * @return	number of output bits of the circuit
	 */
	size_t outputSize() const {
		return n_outputs;
	}
}; // class Circuit

} // namespace emp

#endif // EMP_CIRCUIT_FILE_H__
