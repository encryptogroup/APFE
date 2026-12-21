#ifndef EMP_CTR_ENCRYPTION_H__
#define EMP_CTR_ENCRYPTION_H__

#include "bit.h"
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace emp {
	class CtrEncryption {
		public:
		const size_t block_size; // in bytes
		const size_t key_size; 	// in bytes

		CtrEncryption(size_t block_size, size_t key_size) : block_size(block_size), key_size(key_size) {}
		virtual ~CtrEncryption() {}
		virtual std::string getLabel() = 0;

		// LOCAL
		virtual void encrypt(const uint8_t* key, const uint8_t* iv, const uint8_t* msg, size_t msg_len, uint8_t* out) = 0;
		virtual void encrypt(const std::vector<uint8_t>& key, const std::vector<uint8_t>& iv, const std::vector<uint8_t>& msg, std::vector<uint8_t>& out) {
			assert(key.size() == key_size);
			assert(iv.size() == block_size);
			assert(out.size() == msg.size());
			encrypt(key.data(), iv.data(), msg.data(), msg.size(), out.data());
		}

		// CIRCUIT
		virtual void encrypt(const Bit* key, const Bit* iv, const Bit* msg, const size_t msg_len, Bit* out) = 0;
		virtual void encrypt(const std::vector<Bit>& key, const std::vector<Bit>& iv, const std::vector<Bit>& msg, std::vector<Bit>& out) {
			assert(key.size() * 8 == key_size);
			assert(iv.size() * 8 == block_size);
			assert(out.size() == msg.size());
			encrypt(key.data(), iv.data(), msg.data(), msg.size(), out.data());
		};
	};
}

#endif // EMP_CTR_ENCRYPTION_H__
