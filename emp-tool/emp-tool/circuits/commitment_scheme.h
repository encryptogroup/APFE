#ifndef EMP_COMMITMENT_SCHEME_H__
#define EMP_COMMITMENT_SCHEME_H__

#include <cstddef>
#include <cstdint>
#include <vector>

#include "bit.h"

namespace emp {

class CommitmentScheme {
	private:
	size_t sec_size;

	public:
	CommitmentScheme(size_t secret_size);
	virtual ~CommitmentScheme();

	virtual void sampleSec(std::vector<uint8_t>& secret);
	virtual void commit(const uint8_t* secret, const std::vector<uint8_t>& message, std::vector<uint8_t>& out);
	virtual void commit(const uint8_t* secret, const uint8_t* message, const size_t n_bytes, std::vector<uint8_t>& out) = 0;
	virtual void commit(const std::vector<Bit>& secret, const std::vector<Bit>& message, std::vector<Bit>& output) = 0;
	virtual bool open(const uint8_t* secret, const std::vector<uint8_t>& message, const std::vector<uint8_t>& commitment) = 0;

	size_t secSize() const; // #bytes
	virtual size_t commSize(size_t msg_size) const = 0; // #bytes

	virtual std::string getLabel() = 0;
}; // class CommitmentScheme

} // namespace emp

#endif // EMP_COMMITMENT_SCHEME_H__
