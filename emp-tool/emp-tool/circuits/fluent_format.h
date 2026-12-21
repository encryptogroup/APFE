#ifndef EMP_FLUENT_FORMAT_H__
#define EMP_FLUENT_FORMAT_H__

#include "circuit_file.h"
#include "emp-tool/emp-tool.h"

#include <fstream>
#include <string>
#include <vector>

namespace emp {

/**
 * Base class representing a Gate that can be evaluated either in circuit (using the globally set CircuitExecution) or locally (i.e. in plain)
 */
class Gate {
	public:
	virtual ~Gate() {};

	/**
	 * evaluate this gate using CircuitExecution::getCircExec() on the provided wires
	 *
	 * @param wires	array of wire labels (must be large enough to contain the wire labels used by this gate)
	 */
	virtual void evaluate(block* wires) const = 0;

	virtual void evaluate_optimzed(block* wires, const bool* inputs, size_t offset) const = 0;

	virtual void evaluate_optimzed(block* wires, const bool* inputs, size_t offset, const block* input_shares) const = 0;

	/**
	 * evaluate this gate locally in plain on the provided wires
	 *
	 * @param wires	array of plaintext wires (must be large enough to contain the wires used by this gate)
	 */
	virtual void evaluate_local(bool* wires) const = 0;
};

/* Class for parsing and evaluating universal circuits in the .spfe format and their programming in the .spfe.prog format
 *
 * File Format (see https://github.com/encryptogroup/FLUENT):
 * programming bits are not included in the .spfe file but stored in a separat file (.spfe.prog) and are mapped implicitly by the given order.
 *
 * In the .spfe file itself each line begins with a single character indicating the meaning of the following wire IDs:
 *
 * C in1, in2, in3, ...
 * => list of circuit input wire IDs
 *
 * X in1 in2 out1 out2 (+1 programming bit p)
 * => X_Gate(in1, in2, out1, out2; p) {
 * 		out1 <- p ? in2 : in1
 * 		out2 <- p ? in1 : in2
 * 	}
 *
 * Y in1 in2 out (+1 programming bit p)
 *	=> Y-Gate(in1 in2 out; p) {
 *		out <- p ? in1 : in2
 *	}
 *
 * U in1 in2 out (+4 programming bits p1, p2, p3, p4)
 * => U-Gate(in1, in2, out; p1, p2, p3, p4) {
 *		if (!in1 & !in2) out <- p1
 *		if (!in1 &  in2) out <- p2
 *		if ( in1 & !in2) out <- p3
 *		if ( in1 &  in2) out <- p4
 *	}
 *
 * O out1, out2, out3, ...
 * => list of circuit outputs
 *
 * every other line (e.g. I, S, 0, 1) are ignored as they are not relevant for our usecase!
 */
class FluentFormat : public Circuit {
	private:
	std::vector<Gate*> gates;	// list of gates in topological order (same as in the .pfe file)
	std::vector<int> inputs;	// list of input wire IDs
	std::vector<int> outputs;	// list of output wire IDs

	/**
	 * parse the given file only to set the counters
	 *
	 * @param f	the file to parse. its assumed to be in .spfe format. it might crash or run forever if the file is not properly formatted
	 */
	void set_wire_counts(FILE* f);

	public:
	/**
	 * Constructor
	 *
	 * @param uc_file	path to the circuit file in .spfe format
	 */
	FluentFormat(const std::string& uc_file);

	~FluentFormat();

	/**
	 * evaluate this circuit using CircuitExecution::getCircExec() on the provided programming and input bits
	 *
	 * @param output	output parameter to store the output shares of the circuit (must be of size >= outSize())
	 * @param prog		shares of the programming bits (must be of size >= progSize())
	 * @param input		shares of the input bits (must be of size >= inputSize())
	 */
	virtual void compute(block* output, const block* prog, const block* input) const;

	virtual void compute_optimized(block* output, const bool* prog, block* input, const block* prog_shares = nullptr) const;

	/**
	 * evaluate this circuit locally (in plain) on the provided programming and input bits
	 *
	 * @param output	output parameter to store the outputs of the circuit (must point to allocated memory of size >= outSize() bits)
	 * @param prog		programming bits (must be of size >= progSize())
	 * @param input		input bits (must be of size >= inputSize())
	 */
	void compute_plain(void* output, const bool* prog, const void* input) const;

	/**
	 * reads the programming bits from the provided file
	 *
	 * Note, that the function may crash or run forever if the prog_file is malformed!
	 *
	 * @param prog_file	path to the programming file (assumed .spfe.prog) containing only zeros and ones
	 * @param out		output parameter to store the read programming bits (must be as large as the number of 0/1s in the file)
	 * return			the number of read (and wrote to out) programming bits
	 */
	static size_t read_programming_file(const std::string& prog_file, bool* out);

	static size_t read_programming_file(const std::string& prog_file, Bit* out, int party = PUBLIC);
}; // class FluentFormat

} // namespace emp

#endif // EMP_FLUENT_FORMAT_H__
