#ifndef EMP_HASH_FUNCTION_H__
#define EMP_HASH_FUNCTION_H__

#include "bit.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace emp {
	class HashFunction {
		public:
		const size_t digest_size; // in bytes

		HashFunction(size_t digest_size) : digest_size(digest_size) {}
		virtual ~HashFunction() {};
		virtual std::string getLabel() = 0;

		// LOCAL
		virtual void digest(const uint8_t* msg, const size_t msg_len, uint8_t* out) = 0;
		virtual void digest(const std::vector<uint8_t>& msg, std::vector<uint8_t>& out) {
			assert(out.size() == digest_size);
			digest(msg.data(), msg.size(), out.data());
		}

		// CIRCUIT
		virtual void digest(const Bit* msg, const size_t msg_len, Bit* out) = 0;
		virtual void digest(const std::vector<Bit>& msg, std::vector<Bit>& out) {
			assert(out.size() * 8 == digest_size);
			digest(msg.data(), msg.size(), out.data());
		}
		virtual void digest(const Bit** msgs, const size_t* msg_lens, const size_t msg_count, Bit* out) = 0;
	};
}

#endif // EMP_HASH_FUNCTION_H__
