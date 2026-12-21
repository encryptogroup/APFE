#ifndef EMP_LOWMCHASH_H__
#define EMP_LOWMCHASH_H__

#include "lowmc.h"
#include "hash_function.h"

namespace emp {

class LowMCHash_local {
	private:
	static const size_t nrSBoxes = 66;
	static const size_t blockSize = 512;
	static const size_t keySize = 256;
	static const size_t nrRounds = 18;
	static const size_t rate = 256;
	static const size_t cap = blockSize - rate; // capacity

	LowMC_local<nrSBoxes,blockSize,keySize,nrRounds> cipher;

	public:
	static const size_t digestSize = rate;

	LowMCHash_local(const LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* instantiation = nullptr);
	void digest(const uint8_t* msg, size_t msg_len, uint8_t* out);
}; // class LowMCHash_local

class LowMCHash_circuit {
	private:
	static const size_t nrSBoxes = 66;
	static const size_t blockSize = 512;
	static const size_t keySize = 256;
	static const size_t nrRounds = 18;
	static const size_t rate = 256;
	static const size_t cap = blockSize - rate; // capacity

	LowMC_circuit<nrSBoxes,blockSize,keySize,nrRounds> cipher;

	public:
	static const size_t digestSize = rate;

	LowMCHash_circuit(const LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* instantiation = nullptr);
	void digest(const Bit* msg, size_t msg_len, Bit* out);
	void digest(const std::vector<Bit>& message, std::vector<Bit>& out);
}; // class LowMCHash_circuit

class LowMCHash : public HashFunction {
	public:
	static const size_t DIGEST_SIZE = 64; // bytes
	static const std::string LABEL;

	LowMCHash();

	virtual std::string getLabel() override;
	virtual void digest(const uint8_t* msg, const size_t msg_len, uint8_t* out) override;
	virtual void digest(const Bit* msg, const size_t msg_len, Bit* out) override;
	virtual void digest(const Bit** msgs, const size_t* msg_lens, const size_t msg_count, Bit* out) override;
}; // class LowMCHash

class LowMCHash_bristol {
	private:
	static const size_t blockSize = 512;
	static const size_t rate = 256;
	static const size_t cap = blockSize - rate; // capacity

	LowMC_bristol<66,blockSize,256,18> cipher;

	public:
	static const size_t digestSize = rate;

	LowMCHash_bristol();
	void digest(const Bit* msg, size_t msg_len, Bit* out);
	void digest(const std::vector<Bit>& message, std::vector<Bit>& out);
}; // class LowMCHash_bristol

} // namespace emp

#endif // EMP_LOWMCHASH_H__
