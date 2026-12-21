#ifndef EMP_HASH_COMMIT_H__
#define EMP_HASH_COMMIT_H__

#include "commitment_scheme.h"
#include <emp-tool/circuits/commitment_scheme.h>
#include <emp-tool/circuits/hash_function.h>

namespace emp {

template<typename H>
class HashCommitment : public CommitmentScheme {
	static_assert(std::is_base_of<HashFunction, H>::value, "H must derive from HashFunction");
	static_assert(H::DIGEST_SIZE > 0, "H must define 'static const size_t DIGEST_SIZE' (digest size in bytes)");
	static_assert(std::is_same<decltype(H::LABEL), const std::string>::value, "H must define 'static const std::string LABEL'");

	private:
	static H h;

	public:
	static const size_t kappa = 16;				/*! security parameter in bytes */
	static const size_t rand_size = 3 * kappa;	/*! randomness size in bytes */
	static const size_t hash_size = H::DIGEST_SIZE;	/*! hash size in bytes */
	static const std::string LABEL;

	typedef std::array<uint8_t, rand_size> Secret;
	typedef std::array<uint8_t, hash_size> Commitment;

	static Commitment commit(const Secret& secret, const void* message, const size_t n_bytes) {
		Commitment c;

		// concat inputs = secret || message
		std::vector<uint8_t> in(secret.size() + n_bytes);
		std::memcpy(in.data(), secret.data(), secret.size());
		std::memcpy(in.data() + secret.size(), message, n_bytes);

		// HASH EVALUATION
		h.digest(in.data(), in.size(), c.data());

		return c;
	}

	static Commitment commit(const Secret& secret, const std::vector<uint8_t>& message) {
		return commit(secret, message.data(), message.size());
	}

	static bool open(const Secret& secret, const std::vector<uint8_t>& message, const Commitment& comm);

	static void recalc(const std::vector<Bit>& secret, const std::vector<Bit>& message, std::vector<Bit>& out) {
		assert(out.size() >= (8 * hash_size));

		const Bit* inputs[2] = {
			secret.data(),
			message.data()
		};
		const size_t input_sizes[2] = {
			secret.size(),
			message.size()
		};

		h.digest(
			inputs,
			input_sizes,
			2,
			out.data()
		);
	}


	using CommitmentScheme::commit;
	HashCommitment() : CommitmentScheme(rand_size) {}

	void commit(const uint8_t* secret, const uint8_t* message, const size_t n_bytes, std::vector<uint8_t>& out) override {
		assert(out.size() >= hash_size);

		// concat inputs = secret || message
		std::vector<uint8_t> in(secSize() + n_bytes);
		std::memcpy(in.data(), secret, secSize());
		std::memcpy(in.data() + secSize(), message, n_bytes);

		// HASH EVALUATION
		h.digest(in.data(), in.size(), out.data());
	}

	void commit(const std::vector<Bit>& secret, const std::vector<Bit>& message, std::vector<Bit>& output) override {
		recalc(secret, message, output);
	}

	bool open(const uint8_t* secret, const std::vector<uint8_t>& message, const std::vector<uint8_t>& commitment) override {
		std::vector<uint8_t> c(commitment.size());
		commit(secret, message, c);
		return c == commitment;
	}

	size_t commSize(size_t msg_size) const override {
		return hash_size;
	}

	std::string getLabel() override {
		return LABEL;
	}
}; // class HashCommitment

template<typename H>H HashCommitment<H>::h;
template<typename H>const std::string HashCommitment<H>::LABEL = std::string("HashCommitment_") + H::LABEL;

} // namespace emp

#endif // EMP_HASH_COMMIT_H__
