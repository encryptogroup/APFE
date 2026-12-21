#include "commitment_scheme.h"
#include "emp-tool/utils/prg.h"

using namespace emp;

CommitmentScheme::CommitmentScheme(size_t secret_size) : sec_size(secret_size) {};

CommitmentScheme::~CommitmentScheme() {}

void CommitmentScheme::sampleSec(std::vector<uint8_t>& secret) {
	PRG().random_data(secret.data(), secret.size());
}

size_t CommitmentScheme::secSize() const {
	return sec_size;
}

void CommitmentScheme::commit(const uint8_t* secret, const std::vector<uint8_t>& message, std::vector<uint8_t>& out) {
	commit(secret, message.data(), message.size(), out);
}
