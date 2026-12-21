#ifndef EMP_DUAL_EXECUTION_H__
#define EMP_DUAL_EXECUTION_H__

#include <emp-tool/emp-tool.h>


namespace emp {

/**
 * Implementing the Dual Execution approach (https://dl.acm.org/doi/abs/10.1109/SP.2012.43)
 *
 * Note, that this class is only an abstraction layer for the authenticated 2PC implementation and is therefore not secure as a standalone protocol, as it lacks a proper comparison protocol in the end to verify that both executions produce the same result. Here, this check is done by exchanging and comparing the hash values of the wire labels in plain.
 *
 * In the first execution ALICE acts as generator (and BOB as evaluator). For the second execution the parties change their roles, i.e. ALICE as evaluator
 */
class DualExecution {
	private:
		bool is_exec_set;	/*! stores if a ProtocolExecution is currently set (true) or not (false) */
		block delta;		/*! the generator delta (depending on party its either the delta for the first or the second execution) */

		CircuitExecution* circ_exec[2];		/*! the CircuitExecution objects for both of the two executions */
		ProtocolExecution* prot_exec[2];	/*! the ProtocolExecution objects for both of the two executions */

	protected:
		IOChannel* io;	/*! the IO object, here we only use NetIO */
		int party;	/*! the role of the party = {ALICE, BOB} running this instance */

		// No matter which party instantiates the ProtocolExecution as Generator/Evaluator, it is hardcoded, that ALICE always generates and vice versa.
		static const int EVALUATOR = BOB;	/*! the party-ID of the evaluator */
		static const int GENERATOR = ALICE;	/*! the party-ID of the generator */

		// Especially for input sharing, the same party must change its identity from one to the other execution.
		int CLIENT;	/*! the party-ID that acts as client, i.e. the party verifying the other parties input */
		int SERVER;	/*! the party-ID that acts as server, i.e. the party holding the authenticated/committed input */

	public:
	/**
	 * Constructor
	 *
	 * initialize the Circuit- and ProtocolExecution objects, set io, party and delta
	 *
	 * @param io	the io channel to be used for communication between the party, here we only allow a NetIO channel
	 * @param party	id of the executing party
	 */
	DualExecution(IOChannel* io, int party);

	/** Destructor */
	virtual ~DualExecution();

	protected:
	/**
	 * setup environment for running the exec_idx-th execution
	 *
	 * - set the global Circuit- and ProtocolExecution objects
	 * - set the CLIENT and SERVER party-ids
	 *
	 * Note, that before an execution is set, it is not possible to run any protocol steps (e.g. input sharing, communication)
	 *
	 * @param exec_idx	index of the execution = {0, 1}
	 */
	void setExecution(const size_t exec_idx);

	/**
	 * unsets the execution environment
	 */
	void unsetExecution();

	/**
	 * run a single circuit execution and open the result to the evaluating party
	 *
	 * Note, that the size of in1, in2, out_plain, and out_share must fit the input/output size of the circuit defined in circuit_file
	 *
	 * @param circuit		Circuit object to be evaluated
	 * @param in1			first plaintext input (its content is only relevant if party == ALICE; allocated memory must be >= ceil(circuit->input1Size() / 8) bytes)
	 * @param in2			second plaintext input (its content is only relevant if party == BOB; allocated memory must be >= ceil(circuit->input2Size() / 8) bytes)
	 * @param out_plain		output parameter to store the plaintext result of the execution (it will only be written if party == CLIENT in the currently set execution; allocated memory must be >= ceil(circuit->outputSize() / 8) bytes)
	 * @param out_share		output parameter to store the Yao-share of the execution result (out_share.size() >= circuit->outputSize())
	 */
	void single_execution(const Circuit* circuit, const void* in1, const void* in2, void* out_plain, Integer& out_share) const;

	protected:
	/**
	 * prepare the wire labels sampled during the role as generator (helper for output_verification)
	 *
	 * copy the self generated wire labels from one execution (as generator: zero_shares) representing the real wire values from the other execution (as evaluator: plain) to the out_labels array
		*
		* @param plain			plain wire values revealed in the execution where this party acted as evaluator (allocated memory must be >= ceil(zero_shares.size() / 8) bytes)
		* @param zero_shares	wire labels (representing zero) generated in the execution where this party acted as generator
		* @param out_labels		output parameter to store the resulting wire labels. Its size must be >= zero_shares.size()
	 */
	void prepare_generator_labels(const void* plain, const Integer& zero_shares, block* out_labels) const;

	/**
	 * prepare the wire labels received during the role as evaluator (helper for output_verification)
	 *
	 * copy the wire labels received during circuit evaluation (acting as evaluator) to the out_labels array
	 *
	 * @param output_shares	wire labels received during the circuit execution where this party acted as evaluator
	 * @param out_labels		output parameter to store the wire labels of the circuit evaluation. It size must be >= output_shares.size()
	 */
	void prepare_evaluator_labels(const Integer& output_shares, block* out_labels) const;

	/**
	 * verify that the prepared wire labels of both parties match (helper for output_verification)
	 *
	 * exchange the hash of the prepared labels in plain and check for equality.
	 * WARNING: this is not secure against malicious adversaries without further modifications! The proposed malicious secure verification protocol is not implemented here!
	 *
	 * @param labels		array (size >= labels_size) of wire labels to be verified
	 * @param labels_size	number of labels-elements to be verified
	 * @return				true, iff the verification was successful
	 */
	bool verify_labels(const block* labels, const size_t labels_size) const;

	/**
	 * verify that the output of both circuit executions are equal
	 *
	 * In the circuit execution acting as evaluator the party learns the output wire labels as well as the plain value. With this plain value the party knows which of the generated wire labels the other party should have learned during the other execution (acting as generator).
	 * The output wire labels of the first and the second execution get hashed and compared between the two parties. If the hash value (and hence the wire labels for both executions) match, both executions must have been honestly executed.
	 *
	 * It must hold: share0.size() == share1.size()
	 *
	 * @param plain		the plain value received during the execution acting as evaluator (allocated memory must be of size >= ceil(share0.size() / 8))
	 * @param share0	the output share of the first execution
	 * @param share1	the output share of the second execution
	 * @return			true, iff the verification was successful
	 */
	bool output_verification(const void* plain, const Integer& share0, const Integer& share1) const;

	public:
	/**
	 * evaluate the given circuit according to the dual execution paradigm
	 *
	 * @param circuit	A Circuit object to be evaluated
	 * @param inA		first (aka ALICE's) input (allocated memory must be of size >= ceil(circuit->input1Size() / 8) bytes)
	 * @param inB		second (aka BOB's) input (allocated memory must be of size >= ceil(circuit->input2Size() / 8) bytes)
	 * @param out		output parameter to store the result of the circuit evaluation (allocated memory must be of size >= ceil(circuit->outputSize() / 8) bytes)
	 * @return			true, iff the evaluation and the following verification steps were successful
	 */
	virtual bool eval_circuit(const Circuit* circuit, const void* in1, const void* in2, void* out);

}; // class DualExecution

} // namespace emp

#endif // EMP_DUAL_EXECUTION_H__
