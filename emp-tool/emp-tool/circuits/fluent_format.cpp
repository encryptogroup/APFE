#include "fluent_format.h"

#include "emp-tool/utils/utils.h"
#include <cstdio>
#include <emp-tool/circuits/bristol_format.h>
#include <emp-tool/circuits/fluent_format.h>
#include <fstream>

namespace emp {

/**
* Implements a Y-Gate
*
* This gate is a two-input (in1, in2), one-output (out) gate that can be programmed using another programming input (prog).
* The gate evaluates to out <- in2 for prog=0 and out <- in1 for prog=1
*
* The implementation results in AND-size = AND-depth = 1; XOR-size(Y) = XOR-depth = 2;
*/
class Y_Gate : public Gate {
	private:
	size_t prog, in1, in2, out; // indices to the 'wires' vector for programming, input 1, input 2, and output wire, respectively

	public:
	/**
	 * Constructor
	 *
	 * @param prog	wire-index for the programming bit
	 * @param in1	wire-index for the first input
	 * @param in2	wire-index for the second input
	 * @param out	wire-index for the output
	 */
	Y_Gate(size_t prog, size_t in1, size_t in2, size_t out) {
		this->prog = prog;
		this->in1 = in1;
		this->in2 = in2;
		this->out = out;
	}

	void evaluate(block* wires) const override {
		wires[out] = CircuitExecution::getCircExec()->y_gate(
			wires[prog],
			wires[in1], wires[in2]
		);
	}

	void evaluate_optimzed(block* wires, const bool* inputs, size_t offset) const override {
		wires[out] = CircuitExecution::getCircExec()->y_gate(
			inputs[prog - offset],
			wires[in1], wires[in2]
		);
	}

	inline void evaluate_optimzed(block* wires, const bool* inputs, size_t offset, const block*) const override {
		evaluate_optimzed(wires, inputs, offset);
	}

	void evaluate_local(bool* wires) const override{
		bool tmp1 = wires[in1] ^ wires[in2];
		bool tmp2 = tmp1 & wires[prog];
		wires[out] = wires[in2] ^ tmp2;
	}
};

/**
* Implements an X-Gate
*
* This gate is a two-input (in1, in2), two-output (out1, out2) gate that can be programmed using another programming input (prog).
* The gate evaluates to (out1, out2) <- (in1, in2) for prog=0 and (out1, out2) <- (in2, in1) for prog=1
*
* The implementation results in AND-size = AND-depth = 1; XOR-size(Y) = 3; XOR-depth = 2. Note that the parallel gates will also be executed sequentially!
*/
class X_Gate : public Gate {
	private:
	size_t prog, in1, in2, out1, out2; // indices to the 'wires' vector for programming, input 1, input 2, output 1, and output 2, respectively

	public:
	/**
	 * Constructor
	 *
	 * @param prog	wire-index for the programming bit
	 * @param in1	wire-index for the first input
	 * @param in2	wire-index for the second input
	 * @param out1	wire-index for the first output
	 * @param out2	wire-index for the second output
	 */
	X_Gate(size_t prog, size_t in1, size_t in2, size_t out1, size_t out2) {
		this->prog = prog;
		this->in1 = in1;
		this->in2 = in2;
		this->out1 = out1;
		this->out2 = out2;
	}

	void evaluate(block* wires) const override {
		CircuitExecution::getCircExec()->x_gate(
			wires[prog],
			wires[in1], wires[in2],
			wires[out1], wires[out2]
		);
	}

	void evaluate_optimzed(block* wires, const bool* inputs, size_t offset) const override {
		CircuitExecution::getCircExec()->x_gate(
			inputs[prog - offset],
			wires[in1], wires[in2],
			wires[out1], wires[out2]
		);
	}

	inline void evaluate_optimzed(block* wires, const bool* inputs, size_t offset, const block*) const override {
		evaluate_optimzed(wires, inputs, offset);
	}

	void evaluate_local(bool* wires) const override {
		bool tmp1 = wires[in1] ^ wires[in2];
		bool tmp2 = tmp1 & wires[prog];
		wires[out1] = wires[in1] ^ tmp2;
		wires[out2] = wires[in2] ^ tmp2;
	}
};

/**
* Implements a Universal-Gate
*
* This gate is a two-input (in1, in2), one-output (out) gate that can be programmed using 4 programming inputs (prog1, prog2, prog3, prog4).
* The gate evaluates to:
* 	out <- prog1 for (in1, in2) = (0, 0)
* 	out <- prog2 for (in1, in2) = (0, 1)
* 	out <- prog3 for (in1, in2) = (1, 0)
* 	out <- prog4 for (in1, in2) = (1, 1)
*
* The implementation uses three Y-Gates resulting in AND-size = 3; AND-depth = 2; XOR-size(Y) = 6; XOR-depth = 4. Note that the parallel gates will also be executed sequentially!
*/
class U_Gate : public Gate {
	private:
	size_t prog, in1, in2, out, tmp;

	public:
	/**
	 * Constructor
	 *
	 * @param prog	wire-index for the first programming bit, the other programming bits will be used as prog+1, prog+2, and prog+3
	 * @param in1	wire-index for the first input
	 * @param in2	wire-index for the second input
	 * @param out	wire-index for the output
	 */
	U_Gate(size_t prog, size_t in1, size_t in2, size_t out, size_t tmp) {
		this->prog = prog;
		this->in1 = in1;
		this->in2 = in2;
		this->out = out;
		this->tmp = tmp;
	}

	void evaluate(block* wires) const override {
		wires[out] = CircuitExecution::getCircExec()->u_gate(
			{wires[prog], wires[prog+1], wires[prog+2], wires[prog+3]},
			wires[in1],
			wires[in2]
		);
	}

	void evaluate_optimzed(block* wires, const bool* inputs, size_t offset) const override {
		size_t p = prog - offset;
		wires[out] = CircuitExecution::getCircExec()->u_gate(
			{inputs[p], inputs[p+1], inputs[p+2], inputs[p+3]},
			wires[in1],
			wires[in2]
		);
	}

	void evaluate_optimzed(block* wires, const bool* inputs, size_t offset, const block* input_shares) const override {
		size_t p = prog - offset;
		wires[out] = CircuitExecution::getCircExec()->u_gate(
			{inputs[p], inputs[p+1], inputs[p+2], inputs[p+3]},
			{input_shares[p], input_shares[p+1], input_shares[p+2], input_shares[p+3]},
			wires[in1],
			wires[in2]
		);
	}

	void evaluate_local(bool* wires) const override {
		Y_Gate(in2, prog + 3, prog + 2, tmp).evaluate_local(wires);
		Y_Gate(in2, prog + 1, prog, tmp + 1).evaluate_local(wires);
		Y_Gate(in1, tmp, tmp + 1, out).evaluate_local(wires);
	}
};

} // namespace emp


using namespace emp;

void FluentFormat::set_wire_counts(FILE* f) {
	n_gates = 0;
	n_wires = 0;
	n_inputs1 = 0; // #programming bits
	n_inputs2 = 0; // #circuit inputs
	n_outputs = 0;

	size_t d_tmp = 0;
	char s_tmp[2];

	// first line, counting the client input wires
	fscanf(f, "%s", s_tmp);
	while (fscanf(f, "%zd", &d_tmp) > 0) {
		n_inputs2++;
	}

	while (s_tmp[0] != 'O') { // each line
		if (fscanf(f, "%s", s_tmp) == EOF) {
			break;
		}

		switch (s_tmp[0]) {
			case 'O': break; // not needed in default case, as the wires must have been created somewhere else
			case 'U': n_inputs1 += 3;// i.e. +=4 (including the 'Y' case)
			case 'X': // same as 'Y'
			case 'Y': n_inputs1++; n_gates++;
			default: {
				while (fscanf(f, "%zd", &d_tmp) > 0) {
					if (d_tmp > n_wires) {
						n_wires = d_tmp;
					}
				}
			}
		}
	}

	while (fscanf(f, "%zd", &d_tmp) > 0) {
		n_outputs++;
	}

	n_wires++; // wires are zero-indexed
}

FluentFormat::FluentFormat(const std::string& uc_file) {
	FILE * f = fopen(uc_file.c_str(), "r");

	if (f == nullptr) {
		std::cerr << "could not open file '" << uc_file << "'" << std::endl;
	} else {
		set_wire_counts(f); // resizes the wires, progs, and inputs vectors
		std::rewind(f);

		gates.reserve(n_gates);
		inputs.resize(n_inputs2);
		outputs.resize(n_outputs);

		size_t d_tmp = 0;
		char s_tmp[2];
		size_t prog = n_wires + 2;

		size_t val = 0; // tmp value for fscanf

		// write gates vector
		while (fscanf(f, "%s", s_tmp) != EOF) { // each line
			switch (s_tmp[0]) {
				case 'C': {
					d_tmp = 0;
					while (fscanf(f, "%zd", &val) > 0) {
						inputs[d_tmp++] = val;
					}
					break;
				}
				case 'X': {
					size_t in1, in2, out1, out2;
					d_tmp = fscanf(f, "%zd%zd%zd%zd", &in1, &in2, &out1, &out2);
					assert(d_tmp == 4);
					gates.push_back(
						new X_Gate(prog, in1, in2, out1, out2)
					);
					prog++;
					break;
				}
				case 'Y': {
					size_t in1, in2, out;
					d_tmp = fscanf(f, "%zd%zd%zd", &in1, &in2, &out);
					assert(d_tmp == 3);
					gates.push_back(
						new Y_Gate(prog, in1, in2, out)
					);
					prog++;
					break;
				}
				case 'U': {
					size_t in1, in2, out;
					d_tmp = fscanf(f, "%zd%zd%zd", &in1, &in2, &out);
					if (d_tmp == 2) { // handle delimiter between input and output wires (if present)
						d_tmp += fscanf(f, "%*[^0-9]%zd", &out);
					}
					assert(d_tmp == 3);
					gates.push_back(
						new U_Gate(prog, in1, in2, out, n_wires)
					);
					prog += 4;
					break;
				}
				case 'O': {
					d_tmp = 0;
					while (fscanf(f, "%zd", &val) > 0) {
						outputs[d_tmp++] = val;
					}
					break;
				}
				default: {
					while (fscanf(f, "%zd", &d_tmp) > 0) {}
					break; // ignore all other lines
				}
			}
		}

		fclose(f);
	}
}

FluentFormat::~FluentFormat() {
	for (auto it: gates) {
		delete it;
	}
}

void FluentFormat::compute(block* output, const block* prog, const block* input) const {
	block* wires = new block[n_wires + 2 + n_inputs1]; // circuit labels (circuit input, intermediate, output) + 2 temporary labeld (to be used by U_Gate) + programming labels

	// COPY INPUT BLOCKS to wires array
	std::memcpy(wires + n_wires + 2, prog, n_inputs1 * sizeof(block)); // programming bits
	for (size_t i = 0; i < n_inputs2; ++i) { // circuit inputs
		wires[inputs[i]] = input[i];
	}

	// EVALUATE CIRCUIT
	for (auto& it: gates) {
		it->evaluate(wires);
	}

	// COPY OUTPUT BLOCKS from wires array
	for (size_t i = 0; i < n_outputs; ++i) {
		output[i] = wires[outputs[i]];
	}

	delete[] wires;
}

void FluentFormat::compute_optimized(block* output, const bool* prog, block* input, const block* prog_shares) const {
	block* wires = new block[n_wires + 2]; // circuit labels (circuit input, intermediate, output) + 2 temporary labeld (to be used by U_Gate)

	// COPY INPUT BLOCKS to wires array
	for (size_t i = 0; i < n_inputs2; ++i) { // circuit inputs
		wires[inputs[i]] = input[i];
	}

	// EVALUATE CIRCUIT
	size_t offset = n_wires + 2;
	if (prog_shares == nullptr) {
		for (auto& it: gates) {
			it->evaluate_optimzed(wires, prog, offset);
		}
	} else {
		for (auto& it: gates) {
			it->evaluate_optimzed(wires, prog, offset, prog_shares);
		}
	}

	// COPY OUTPUT BLOCKS from wires array
	for (size_t i = 0; i < n_outputs; ++i) {
		output[i] = wires[outputs[i]];
	}

	delete[] wires;
}

void FluentFormat::compute_plain(void* output, const bool* prog, const void* input) const {
	bool* wires = new bool[n_wires + 2 + n_inputs1]; // circuit labels (circuit input, intermediate, output) + 2 temporary labeld (to be used by U_Gate) + programming labels

	// COPY INPUT BITS to wires array
	std::memcpy(wires + n_wires + 2, prog, n_inputs1 * sizeof(bool)); // programming bits
	bool* in = new bool[n_inputs2];  // input bits
	to_bool(in, input, n_inputs2);
	for (size_t i = 0; i < n_inputs2; ++i) {
		wires[inputs[i]] = in[i];
	}
	delete[] in;

	// EVALUATE CIRCUIT
	for (auto it: gates) {
		it->evaluate_local(wires);
	}

	// COPY OUTPUT BITS from wires array
	bool* o = new bool[n_outputs];
	for (size_t i = 0; i < n_outputs; ++i) {
		o[i] = wires[outputs[i]];
	}
	from_bool(o, output, n_outputs);
	delete[] o;

	delete[] wires;
}

size_t FluentFormat::read_programming_file(const std::string& prog_file, bool* out) {
	size_t tmp = 0;
	size_t i = 0;

	FILE * f = fopen(prog_file.c_str(), "r");
	if (f == nullptr) {
		std::cerr << "could not open file '" << prog_file << "'" << std::endl;
	} else {
		while (fscanf(f, "%zd", &tmp) != EOF) {
			out[i] = (tmp == 1);
			i++;
		}
		fclose(f);
	}

	return i;
}

size_t FluentFormat::read_programming_file(const std::string& prog_file, Bit* out, int party) {
	size_t tmp = 0;
	size_t i = 0;

	FILE * f = fopen(prog_file.c_str(), "r");
	if (f == nullptr) {
		std::cerr << "could not open file '" << prog_file << "'" << std::endl;
	} else {
		while (fscanf(f, "%zd", &tmp) != EOF) {
			out[i] = Bit(tmp, party);
			i++;
		}
		fclose(f);
	}

	return i;
}
