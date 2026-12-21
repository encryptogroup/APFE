#ifndef EMP_LOWMCCTR_H__
#define EMP_LOWMCCTR_H__

#include "ctr_encryption.h"
#include "lowmc.h"
#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

namespace emp {

template<
	size_t nrSBoxes = 10,
	size_t blockSize = 1024,
	size_t keySize = 128,
	size_t nrRounds = 92>
class LowMCCtr_local {
	private:
	LowMC_local<nrSBoxes,blockSize,keySize,nrRounds> cipher;

	public:
	LowMCCtr_local(const uint8_t* key, const LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* instantiation = nullptr) : cipher(key, instantiation) {}

	void encrypt(const uint8_t* iv, const uint8_t* msg, size_t msg_len, uint8_t* out) {
		const static size_t bsize = blockSize / 8; // blockSize in bytes, i.e. uint8_t's

		size_t nr_rounds = std::ceil(static_cast<double>(msg_len) / bsize);
		std::vector<uint8_t> tmp(bsize);
		std::vector<uint8_t> ctr(iv, iv + bsize);
		for (size_t r = 0; r < nr_rounds - 1; ++r) {
			cipher.encrypt(ctr.data(), tmp.data());
			for (size_t i = 0; i < bsize; ++i) {
				out[r * bsize + i] = msg[r * bsize + i] ^ tmp[i];
			}

			// ++ctr (over the entire vector)
			for (size_t i = 0; i < bsize; ++i) {
				++ctr[i];
				if (ctr[i] > 0) {
					break;
				}
			}
		}

		// last BLOCK (only xor bytes up to the message length)
		// TODO: proper padding
		size_t len = msg_len - ((nr_rounds - 1) * bsize); // remaining message bytes to be xored
		cipher.encrypt(ctr.data(), tmp.data());
		for (size_t i = 0; i < len; ++i) {
			out[(nr_rounds - 1) * bsize + i] = msg[(nr_rounds - 1) * bsize + i] ^ tmp[i];
		}
	}
}; // class LowMCCtr_local

template<
	size_t nrSBoxes = 10,
	size_t blockSize = 1024,
	size_t keySize = 128,
	size_t nrRounds = 92>
class LowMCCtr_circuit {
	private:
	LowMC_circuit<nrSBoxes,blockSize,keySize,nrRounds> cipher;

	public:
	LowMCCtr_circuit(const std::vector<Bit>& key, const LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* instantiation = nullptr) : cipher(key.data(), instantiation) {
		assert(key.size() == keySize);
	}

	LowMCCtr_circuit(const Bit* key, const LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* instantiation = nullptr) : cipher(key, instantiation) {}

	void encrypt(const Bit* iv, const Bit* msg, const size_t msg_len, Bit* out) {
		size_t nr_rounds = std::ceil(static_cast<double>(msg_len) / blockSize);

		std::vector<Bit> tmp(blockSize);

		Integer One(blockSize, 1);
		Integer Ctr(std::vector<Bit>(iv, iv + blockSize));
		for (size_t r = 0; r < nr_rounds - 1; ++r) {
			cipher.encrypt(Ctr.bits.data(), tmp.data());
			for (size_t i = 0; i < blockSize; ++i) {
				out[r * blockSize + i] = msg[r*blockSize + i] ^ tmp[i];
			}
			Ctr = Ctr + One;
		}

		// last BLOCK (only xor bits up to the message length)
		// TODO: proper padding
		size_t len = msg_len - ((nr_rounds - 1) * blockSize);
		cipher.encrypt(Ctr.bits, tmp);
		for (size_t i = 0; i < len; ++i) {
			out[(nr_rounds - 1) * blockSize + i] = msg[(nr_rounds - 1) * blockSize + i] ^ tmp[i];
		}
	}

	void encrypt(const std::vector<Bit>& iv, const std::vector<Bit>& msg, std::vector<Bit>& out) {
		assert(iv.size() == blockSize);
		assert(out.size() == msg.size());
		encrypt(iv.data(), msg.data(), msg.size(), out.data());
	}
}; // class LowMCCtr_circuit

template<
	size_t nrSBoxes = 10,
	size_t blockSize = 1024,
	size_t keySize = 128,
	size_t nrRounds = 92>
class LowMCCtr : public CtrEncryption {
	public:
	static const size_t BLOCK_SIZE = blockSize / 8;
	static const size_t KEY_SIZE = keySize / 8;
	static const std::string LABEL;

	LowMCCtr() : CtrEncryption(BLOCK_SIZE, KEY_SIZE) {}

	virtual void encrypt(const uint8_t* key, const uint8_t* iv, const uint8_t* msg, size_t msg_len, uint8_t* out) override {
		LowMCCtr_local<nrSBoxes,blockSize,keySize,nrRounds>(key).encrypt(iv, msg, msg_len, out);
	}

	virtual void encrypt(const Bit* key, const Bit* iv, const Bit* msg, const size_t msg_len, Bit* out) override {
		LowMCCtr_circuit<nrSBoxes,blockSize,keySize,nrRounds>(key).encrypt(iv, msg, msg_len, out);
	}

	virtual std::string getLabel() override {
		return LABEL;
	}
}; // class LowMCCtr

template<size_t nrSBoxes, size_t blockSize, size_t keySize, size_t nrRounds>
const std::string LowMCCtr<nrSBoxes, blockSize, keySize, nrRounds>::LABEL = std::string("LowMCCtr-") + std::to_string(BLOCK_SIZE * 8) + "-" + std::to_string(KEY_SIZE * 8);

typedef LowMCCtr<10, 1024, 128, 92> LowMCCtr_small;
typedef LowMCCtr<66, 512, 256, 18> LowMCCtr_fast;

template<
	size_t nrSBoxes = 10,
	size_t blockSize = 1024,
	size_t keySize = 128,
	size_t nrRounds = 92>
class LowMCCtr_bristol {
	private:
	LowMC_bristol<nrSBoxes,blockSize,keySize,nrRounds> cipher;

	public:
	LowMCCtr_bristol(const std::vector<Bit>& key) : cipher(key) {
		assert(key.size() == keySize);
	}

	LowMCCtr_bristol(const Bit* key) : cipher(key) {}

	void encrypt(const Bit* iv, const Bit* msg, const size_t msg_len, Bit* out) {
		size_t nr_rounds = std::ceil(static_cast<double>(msg_len) / blockSize);

		std::vector<Bit> tmp(blockSize);

		Integer One(blockSize, 1);
		Integer Ctr(std::vector<Bit>(iv, iv + blockSize));
		for (size_t r = 0; r < nr_rounds - 1; ++r) {
			cipher.encrypt(Ctr.bits.data(), tmp.data());
			for (size_t i = 0; i < blockSize; ++i) {
				out[r * blockSize + i] = msg[r*blockSize + i] ^ tmp[i];
			}
			Ctr = Ctr + One;
		}

		// last BLOCK (only xor bits up to the message length)
		// TODO: proper padding
		size_t len = msg_len - ((nr_rounds - 1) * blockSize);
		cipher.encrypt(Ctr.bits, tmp);
		for (size_t i = 0; i < len; ++i) {
			out[(nr_rounds - 1) * blockSize + i] = msg[(nr_rounds - 1) * blockSize + i] ^ tmp[i];
		}
	}

	void encrypt(const std::vector<Bit>& iv, const std::vector<Bit>& msg, std::vector<Bit>& out) {
		assert(iv.size() == blockSize);
		assert(out.size() == msg.size());
		encrypt(iv.data(), msg.data(), out.data());
	}
}; // class LowMCCtr_bristol

} // namespace emp

#endif // EMP_LOWMCCTR_H__
