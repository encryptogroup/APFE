#include "lowmchash.h"
#include "hash_function.h"
#include <cstring>
#include <string>

using namespace emp;

// ### LOCAL
LowMCHash_local::LowMCHash_local(const LowMCInstantiation<66,blockSize,256,18>* instantiation) : cipher(std::bitset<256>(0), instantiation) {}

void LowMCHash_local::digest(const uint8_t* msg, size_t msg_len, uint8_t* out) {
	static const size_t rate_B = rate / 8;
	static const size_t blockSize_B = blockSize / 8;

	size_t nr_rounds = std::ceil(static_cast<double>(msg_len) / rate_B);

	std::vector<uint8_t> state(blockSize_B, 0);
	for (size_t r = 0; r < nr_rounds - 1; ++r) {
		for (size_t i = 0; i < rate_B; ++i) {
			state[i] ^= msg[r * rate_B + i];
		}
		cipher.encrypt(state.data());
	}

	for (size_t i = 0; i < msg_len - ((nr_rounds-1)*rate_B); ++i) {
		state[i] ^= msg[(nr_rounds-1) * rate_B + i];
	}

	cipher.encrypt(state.data());

	std::memcpy(out, state.data(), rate_B * sizeof(uint8_t)); // out = tmp (first rate bits)
}

// ### CIRCUIT
LowMCHash_circuit::LowMCHash_circuit(const LowMCInstantiation<66,blockSize,256,18>* instantiation) : cipher(nullptr, instantiation) {}

void LowMCHash_circuit::digest(const Bit* msg, size_t msg_len, Bit* out) {
	size_t nr_rounds = std::ceil(static_cast<double>(msg_len) / rate);

	std::vector<Bit> state(blockSize, Bit(false, PUBLIC));
	for (size_t r = 0; r < nr_rounds - 1; ++r) {
		for (size_t i = 0; i < rate; ++i) {
			state[i] ^= msg[r * rate + i];
		}
		cipher.encrypt(state.data());
	}

	for (size_t i = 0; i < msg_len - ((nr_rounds-1)*rate); ++i) {
		state[i] ^= msg[(nr_rounds-1) * rate + i];
	}
	cipher.encrypt(state.data());

	std::memcpy(out, state.data(), rate * sizeof(Bit));
}

void LowMCHash_circuit::digest(const std::vector<Bit>& msg, std::vector<Bit>& out) {
	assert(out.size() == rate);
	digest(msg.data(), msg.size(), out.data());
}

// ### LowMCHash
const std::string LowMCHash::LABEL = "LowMCHash";

LowMCHash::LowMCHash() : HashFunction(DIGEST_SIZE) {}

std::string LowMCHash::getLabel() {
	return LABEL;
}

void LowMCHash::digest(const uint8_t* msg, const size_t msg_len, uint8_t* out) {
	LowMCHash_local().digest(msg, msg_len, out);
}

void LowMCHash::digest(const Bit* msg, const size_t msg_len, Bit* out) {
	LowMCHash_circuit().digest(msg, msg_len, out);
}

void LowMCHash::digest(const Bit** msgs, const size_t* msg_lens, const size_t msg_count, Bit* out) {
	size_t in_len = 0;
	for (size_t i = 0; i < msg_count; ++i) {
		in_len += msg_lens[i];
	}

	Bit* in = new Bit[in_len];
	Bit* in_tmp = in;
	for (size_t i = 0; i < msg_count; ++i) {
		std::memcpy(in_tmp, msgs[i], msg_lens[i] * sizeof(Bit));
		in_tmp += msg_lens[i];
	}

	LowMCHash_circuit().digest(in, in_len, out);
}

// ### BRISTOL
LowMCHash_bristol::LowMCHash_bristol() : cipher() {}

void LowMCHash_bristol::digest(const Bit* msg, size_t msg_len, Bit* out) {
	size_t nr_rounds = std::ceil(static_cast<double>(msg_len) / rate);

	std::vector<Bit> state(blockSize, Bit(false, PUBLIC));
	for (size_t r = 0; r < nr_rounds - 1; ++r) {
		for (size_t i = 0; i < rate; ++i) {
			state[i] ^= msg[r * rate + i];
		}
		cipher.encrypt(state.data());
	}

	for (size_t i = 0; i < msg_len - ((nr_rounds-1)*rate); ++i) {
		state[i] ^= msg[(nr_rounds-1) * rate + i];
	}
	cipher.encrypt(state.data());

	std::memcpy(out, state.data(), rate * sizeof(Bit));
}

void LowMCHash_bristol::digest(const std::vector<Bit>& msg, std::vector<Bit>& out) {
	assert(out.size() == rate);
	digest(msg.data(), msg.size(), out.data());
}
