#ifndef EMP_SCAM_H__
#define EMP_SCAM_H__

#include "commitment_scheme.h"
#include "ctr_encryption.h"
#include "hash_function.h"
#include "lowmc_ctr.h"
#include "lowmchash.h"
#include "scam_utils.h"
#include "bit.h"
#include <emp-tool/circuits/commitment_scheme.h>
#include <string>

namespace emp {

/**
 * Implementation of the SCAM commitment scheme instantiated with AES-128 and SHA3-256.
 *
 * This class contains helper classes for the Secret = (key, randomness) and the Commitment = (nonce, hash, cipher) together with a version without the nonce, i.e. CommitmentNoNonce
 *
 * All the algorithms for the commitment scheme are implemented as static member functions. The commit() and open() functions are performed locally, while the recalc() function runs inside a 2PC protocol execution.
 */
template<typename Ctr = LowMCCtr_fast, typename H = LowMCHash>
class SCAM : public CommitmentScheme {
	// Encryption Scheme (Ctr Mode)
	static_assert(std::is_base_of<CtrEncryption, Ctr>::value, "Ctr must derive from CtrEncryption");
	static_assert(Ctr::BLOCK_SIZE > 0, "Ctr must define 'static const size_t BLOCK_SIZE' (block size in bytes)");
	static_assert(Ctr::KEY_SIZE > 0, "Ctr must define 'static const size_t KEY_SIZE' (key size in bytes)");
	static_assert(std::is_same<decltype(Ctr::LABEL), const std::string>::value, "Ctr must define 'static const std::string LABEL'");

	// Hash Function
	static_assert(std::is_base_of<HashFunction, H>::value, "H must derive from HashFunction");
	static_assert(H::DIGEST_SIZE > 0, "H must define 'static const size_t DIGEST_SIZE' (digest size in bytes)");
	static_assert(std::is_same<decltype(H::LABEL), const std::string>::value, "H must define 'static const std::string LABEL'");

	private:
	static Ctr ctr;
	static H h;

	public:
	static const size_t kappa = 16;						/*! security parameter in bytes */
	static const size_t nonce_size = Ctr::BLOCK_SIZE;	/*! nonce (or IV) size in bytes */
	static const size_t key_size = Ctr::KEY_SIZE;		/*! key size in bytes */
	static const size_t rand_size = 3 * kappa;			/*! randomness size in bytes */
	static const size_t hash_size = H::DIGEST_SIZE;		/*! hash size in bytes */

	static const std::string LABEL;

	typedef _SCAM_Secret<nonce_size, key_size, rand_size, hash_size> Secret;
	typedef _SCAM_Commitment<nonce_size, key_size, rand_size, hash_size> Commitment;

	// STATIC
	/**
	 * locally calculate the randomized version of SCAM.commit, i.e. the nonce gets freshly sampled
	 *
	 * @param secret	Secret object (containing key and randomness)
	 * @param message	vector of message bytes to be committed to
	 * @return			Commitment object committing to the provided message and containing the freshly sampled nonce
	 */
	static Commitment commit(const Secret& secret, const std::vector<uint8_t>& message) {
		return commit(secret, message.data(), message.size());
	}

	/**
	 * locally calculate the randomized version of SCAM.commit, i.e. the nonce gets freshly sampled
	 *
	 * @param secret	Secret object (containing key and randomness)
	 * @param message	message to be committed to (allocated memory must be of size >= n_bytes [bytes])
	 * @param n_bytes	size of the message array (in bytes)
	 * @return			Commitment object committing to the provided message and containing the freshly sampled nonce
	 */
	static Commitment commit(const Secret& secret, const void* message, const size_t n_bytes) {
		Commitment c(n_bytes);
		ctr.encrypt(
			secret.key(),
			secret.nonce(),
			(uint8_t*)message,
			c.cipherSize(),
			c.cipher()
		);
		h.digest(
			secret.data(),
			secret.size() - nonce_size,
			c.hash());
		return c;
	}

	/**
	 * locally calculates SCAM.open, i.e. recalculating the commitment and comparing the result
	 *
	 * @param secret	secret to open the commitment
	 * @param message	vector of message bytes
	 * @param comm		commitment to be opened
	 * @return			true iff the opening was successful
	 */
	static bool open(const Secret& secret, const std::vector<uint8_t>& message, const Commitment& comm) {
		Commitment c = commit(secret, message);
		return (c == comm);
	}

	/**
	 * recalculate the SCAM commitment **inside the circuit**, i.e. SCAM.open without the comparison step. The final comparison is meant to be done locally.
	 *
	 * All the parameters are Yao-shares of the corresponding values
	 *
	 * @param secret		secret to recalculate the commitment (Secret share)
	 * @param message		message to be recalculated/opened bits
	 * @param nonce			the nonce to be used for recalculation (in the best case the same as it was used for the initial commitment)
	 * @param out_commNN	output parameter to store the recalculated commitment in (CommitmentNoNonce share). It must hold: out_commNN.size() >= 8*hash_size + message.size()
	 */
	static void recalc(const std::vector<Bit>& secret, const std::vector<Bit>& message, std::vector<Bit>& out) {
		assert(out.size() >= (8 * hash_size) + message.size());

		ctr.encrypt(
			secret.data(),
			Secret::nonce(secret.data()),
			message.data(),
			message.size(),
			Commitment::cipher(out.data())
		);

		h.digest(
			secret.data(),
			secret.size() - 8 * nonce_size,
			out.data()
		);
	}


	// NON-STATIC
	using CommitmentScheme::commit;
	SCAM() : CommitmentScheme(Secret::secretSize()) {}

	void commit(const uint8_t* secret, const uint8_t* message, const size_t n_bytes, std::vector<uint8_t>& out) override {
		assert(out.size() >= Commitment::commSize(n_bytes));

		ctr.encrypt(
			Secret::key(secret),
			Secret::nonce(secret),
			message,
			n_bytes,
			Commitment::cipher(out.data())
		);

		h.digest(
			secret,
			Secret::secretSize() - nonce_size,
			Commitment::hash(out.data())
		);
	}

	void commit(const std::vector<Bit>& secret, const std::vector<Bit>& message, std::vector<Bit>& output) override {
		recalc(secret, message, output);
	}

	bool open(const uint8_t* secret, const std::vector<uint8_t>& message, const std::vector<uint8_t>& commitment) override {
		std::vector<uint8_t> comm(commitment.size());
		commit(secret, message, comm);
		return comm == commitment;
	}

	size_t commSize(size_t msg_size) const override {
		return Commitment::commSize(msg_size);
	}

	std::string getLabel() override {
		return LABEL;
	}
}; // class SCAM

template<typename Ctr, typename H>Ctr SCAM<Ctr, H>::ctr;
template<typename Ctr, typename H>H SCAM<Ctr, H>::h;
template<typename Ctr, typename H>const std::string SCAM<Ctr, H>::LABEL = std::string("SCAM_") + Ctr::LABEL + std::string("_") + H::LABEL;

} // namespace emp

#endif // EMP_SCAM_H__
