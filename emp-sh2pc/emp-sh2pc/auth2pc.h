#ifndef EMP_AUTH_2PC_H__
#define EMP_AUTH_2PC_H__

#include "emp-sh2pc/dual_execution.h"
#include <emp-tool/circuits/lowmc_ctr.h>


namespace emp {

/**
 * Implementation of authenticated 2PC based on the Dual Execution with committed Server input using the SCAM commitment scheme (instantiated with LowMC) and in-circuit recalculation.
 *
 * Here, ALICE acts as the SERVER, providing a commitment to its input. BOB acts as the CLIENT, verifying ALICE's input.
 */
class Authenticated2PC: public DualExecution {
	public:
	/**
	 * Constructor
	 *
	 * initialize the Circuit- and ProtocolExecution objects, set io, party and delta
	 *
	 * @param io	the io channel to be used for communication between the party, here we only allow a NetIO channel
	 * @param party	id of the executing party
	 */
	Authenticated2PC(NetIO* io, int party);

	/** Destructor */
	virtual ~Authenticated2PC();

	protected:
	/**
	 * Evaluate a single circuit execution of the DualExecution paradigm.
	 *
	 * - Before evaluating the circuit from circuit_file, the commitment gets recalculated using the same inputs.
	 * - the output gets blinded (in-circuit) using the masks provided by the CLIENT
	 * - the blinded circuit output gets opened to the evaluating party.
	 *
	 * @param circuit_file		path to the circuit file to be evaluated
	 * @param inS				plaintext input of the server (its content is only relevant if party == ALICE)
	 * @param inC				plaintext input of the client (its content is only relevant if party == BOB)
	 * @param mask_circ			random mask to blid the circuit output (provided by BOB)
	 * @param mask_comm			random mask to blind the commitment recalculation (provided by BOB)
	 * @param secret			secret to recalculate the commitment (provided by ALICE)
	 * @param out_comm_plain	output parameter to store the (blinded) plaintext of the recalculated commitment
	 * @param out_comm_share	output parameter to store the Yao-share of the recalculated commitment
	 * @param out_circ_plain	output parameter to store the (blinded) plaintext of the circuit output (it will only be written if party == CLIENT in the currently set execution)
	 * @param out_circ_share	output parameter to store the Yao-share of the circuit output
	 */
	void single_execution(
			const Circuit* circuit,
			const void* in1, // S
			const void* in2, // C
			const void* mask_circ,
			const std::vector<uint8_t>& mask_comm,
			const SCAM<LowMCCtr_small, LowMCHash>::Secret& secret,
			SCAM<LowMCCtr_small, LowMCHash>::Commitment& out_comm_plain,
			Integer& out_comm_share,
			void* out_circ_plain,
			Integer& out_circ_share) const;

	/**
	 * verify that the output of both executions are equal
	 *
	 * In the circuit execution acting as evaluator the party learns the output wire labels as well as the (blinded) plain values. With this plain values the party knows which of the generated wire labels the other party should have learned during the other execution (acting as generator).
	 * The output wire labels of the first and the second execution get hashed and compared between the two parties. If the hash value (and hence the wire labels for both executions) match, both executions must have been honestly executed.
		* Here, "output" means both, the output of the circuit itself and the prepended commitment recalculation.
	 *
	 * It must hold: comm.size() * 8 >= com_share0.size() == com_share1.size()
	 * It must hold: share0.size() == share1.size()
	 *
	 * @param comm			the (blinded) plain commitment received during the execution acting as evaluator
	 * @param plain			the (blinded) plain value received during the execution acting as evaluator (allocated memory must be of size >= share0.size())
	 * @param com_share0	the Yao-share of the commitment recalculated during the first execution
	 * @param com_share1	the Yao-share of the commitment recalculated during the second execution
	 * @param share0		the circuit-output share of the first execution
	 * @param share1		the circout-output share of the second execution
	 * @return				true, iff the verification was successful
	 */
	bool output_verification(const SCAM<LowMCCtr_small, LowMCHash>::Commitment& comm, const void* plain, const Integer& com_share0, const Integer& com_share1, const Integer& share0, const Integer& share1) const;

	/**
	 * verify if the in-circuit recalculated commitment matches the one provided by ALICE prior to the circuit evaluation.
	 *
	 * BOB unblinds its recalculated commitment and checks both for equality and sends the result to ALICE.
	 *
	 * Note, that the input parameter are only relevant if party == BOB
	 *
	 * @param mask			mask that was used as evaluation input to blind the commitment (known by BOB)
	 * @param orig_comm		commitment (on ALICE's input) that was computed locally and shared by ALICE
	 * @param masked_comm	blinded commitment that was recalculated in-circuit
	 * @return				true, iff the verification was successful
	 */
	bool commitment_verification(const SCAM<LowMCCtr_small, LowMCHash>::Commitment& mask, const SCAM<LowMCCtr_small, LowMCHash>::Commitment& orig_comm, SCAM<LowMCCtr_small, LowMCHash>::Commitment& masked_comm) const;

	public:
	/**
	 * evaluate the given circuit according to the authenticated 2PC protocol
	 *
	 * @param circuit	A Circuit object to be evaluated
	 * @param in1		first (aka ALICE's) input (allocated memory must be of size >= ceil(circuit->input1Size() / 8) bytes)
	 * @param in2		second (aka BOB's) input (allocated memory must be of size >= ceil(circuit->input2Size() / 8) bytes)
	 * @param out			output parameter to store the result of the circuit evaluation (allocated memory must be of size >= ceil(circuit->outputSize() / 8) bytes)
	 * @return				true, iff the evaluation and the following verification steps (dual execution and commitment) were successful
	 */
	virtual bool eval_circuit(const Circuit* circuit, const void* in1, const void* in2, void* out) override;

	/**
	 * evaluate the given universal circuit according to the authenticated 2PC protocol
	 *
	 * Note, that the size of in1, in2, and out must match the circuit description in circuit_file (extended to a multiple of bytes)!
	 *
	 * @param uc_file	path to a FluteFormat universal circuit file (.spfe) to be evaluated
	 * @param prog_file	path to the FluteFormat programming file (.spfe.prog) (aka ALICE's input)
	 * @param in2		input to the circuit (aka BOB's input)
	 * @param out		output parameter to store the result of the circuit evaluation
	 * @return			true, iff the evaluation and the following verification steps (dual execution and commitment) were successful
	 */
	bool eval_uc(const std::string& uc_file, const std::string& prog_file, const void* in, void* out);
}; // class Authenticated2PC

} // namespace emp

#endif // EMP_AUTH_2PC_H__
