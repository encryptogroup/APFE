#ifndef EMP_PRINT_CIRC_EXEC_H__
#define EMP_PRINT_CIRC_EXEC_H__

#include "emp-tool/execution/circuit_execution.h"
#include <string>
#include <fstream>

namespace emp {

/*
 * works only without public inputs - they will be ignored. Note, that the default constructor for Bit() queries a public label.
 */
class PrintCircExec: public CircuitExecution {
	private:
		//uint64_t n_public = 0; // debug
		void count_public();

	private:
	uint64_t n_and = 0;
	uint64_t n_xor = 0;
	uint64_t n_inv = 0;
	uint64_t wid = -1;

	std::string filename;
	std::ofstream fout;

	// TODO define public wires
	static const uint64_t wid_zero = 0;
	static const uint64_t wid_one = 1;

	public:
	enum WireValue {
		public_zero = 0,
		public_one = 1,
		secret_val = 2
	};

	struct Wire {
		uint64_t value;
		uint64_t id;

		Wire() : value(), id() {}

		Wire(const block* wire) {
			uint64_t* w = (uint64_t*)wire;
			value = w[1];
			id = w[0];
		}

		Wire(uint64_t value, uint64_t id) {
			this->value = value;
			this->id = id;
		}

		Wire(bool value) {
			if (value) {
				this->value = public_one;
				this->id = wid_one;
			} else {
				this->value = public_zero;
				this->id = wid_zero;
			}
		}

		block to_block() const {
			return makeBlock(value, id);
		}

		bool is_public() const {
			return value == public_zero or value == public_one;
		}
	};


	PrintCircExec(std::string filename);

	void finalize(uint64_t n_input1, uint64_t n_input2, uint64_t n_output);

	block private_label(bool b);
	block public_label(bool b) override;
	block and_gate(const block& a, const block& b) override;
	block and_gate(const block& label, const bool plain) override;
	block xor_gate(const block&a, const block& b) override;
	block not_gate(const block&a) override;
	uint64_t num_and() override;

	/**
	 * writes and/xor/not gate with the given input wire IDs to fout and returns the new output wire ID
	 */
	uint64_t print_and(uint64_t id_a, uint64_t id_b);
	uint64_t print_xor(uint64_t id_a, uint id_b);
	uint64_t print_not(uint64_t id);
};
}
#endif
