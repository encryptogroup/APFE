#include "sha3_256.h"
#include "hash_function.h"

using namespace emp;

// Sets up BristolFashion circuit for calculating Keccak_f, and allocates some space and constants.
SHA3_256_Calculator::SHA3_256_Calculator() {
	zero = CircuitExecution::getCircExec()->public_label(false);
	one = CircuitExecution::getCircExec()->public_label(true);
	FILE * keccak_f_txt = fmemopen(emp_tool_circuits_files_bristol_fashion_Keccak_f_txt,
			emp_tool_circuits_files_bristol_fashion_Keccak_f_txt_len,
			"r");
	keccak_f = std::unique_ptr<BristolFashion>(new BristolFashion(keccak_f_txt));
	fclose(keccak_f_txt);
}

// The Keccak circuit uses different endianness, so this calculates "equivalent" addresses (in bits).
size_t SHA3_256_Calculator::keccak_address_translator(size_t i) {
	return ((8 * (199 - (i/8))) + (i % 8));
}

// Calculate the sha3_256 of a bunch of blocks (essentially concatenates the arrays "inputs")
void SHA3_256_Calculator::sha3_256(block output[], // we'll write 256 blocks to here
		const block ** inputs, // concatenate these to get the bitstring we're hashing.
		const size_t * input_sizes, // the size of each input array, please
		const size_t input_count) { // the number of arrays of blocks in "inputs".
	size_t index, i, j;
	for (i = 0; i < 1600; ++i) {
		blocks[i] = zero;
	}
	index = 0;
	for (i = 0; i < input_count; ++i) {
		for (j = 0; j < input_sizes[i]; ++j) {
			blocks[keccak_address_translator(index)] =
				CircuitExecution::getCircExec()->xor_gate(blocks[keccak_address_translator(index)],
						inputs[i][j]);
			++index;
			if (index == 1088) {
				keccak_f->compute(blocks, blocks);
				index = 0;
			}
		}
	}

	// I do not know why sha3 does this, but it needs to XOR the next byte with 0x06.
	index = 8 * ((index + 7)/8); // round index up to next multiple of 8
	blocks[keccak_address_translator(index + 1)] =
		CircuitExecution::getCircExec()->xor_gate(blocks[keccak_address_translator(index + 1)], one);
	blocks[keccak_address_translator(index + 2)] =
		CircuitExecution::getCircExec()->xor_gate(blocks[keccak_address_translator(index + 2)], one);

	// I do not know why SHA3 does this, but it does.
	blocks[519] = CircuitExecution::getCircExec()->xor_gate(blocks[519], one);

	keccak_f->compute(blocks, blocks);
	for (i = 0; i < 256; ++i) {
		output[i] = blocks[keccak_address_translator(i)];
	}
}

// Calculate the sha3_256 of a bunch of Integers (essentially concatenates the Integers "inputs")
void SHA3_256_Calculator::sha3_256(block output[], // we'll write 256 blocks to here as the output hash.
		const Integer inputs[], // we'll concatenate these, and hash the result.
		const size_t input_count) { // the number of Integers in "inputs"
	size_t index, i, j;
	for (i = 0; i < 1600; ++i) {
		blocks[i] = zero;
	}
	index = 0;
	for (i = 0; i < input_count; ++i) {
		for (j = 0; j < inputs[i].bits.size(); ++j) {
			blocks[keccak_address_translator(index)] =
				CircuitExecution::getCircExec()->xor_gate(blocks[keccak_address_translator(index)],
						inputs[i].bits[j].bit);
			++index;
			if (index == 1088) {
				keccak_f->compute(blocks, blocks);
				index = 0;
			}
		}
	}

	// I do not know why sha3 does this, but it needs to XOR the next byte with 0x06.
	index = 8 * ((index + 7)/8); // round index up to next multiple of 8
	blocks[keccak_address_translator(index + 1)] =
		CircuitExecution::getCircExec()->xor_gate(blocks[keccak_address_translator(index + 1)], one);
	blocks[keccak_address_translator(index + 2)] =
		CircuitExecution::getCircExec()->xor_gate(blocks[keccak_address_translator(index + 2)], one);

	// I do not know why SHA3 does this, but it does.
	blocks[519] = CircuitExecution::getCircExec()->xor_gate(blocks[519], one);

	keccak_f->compute(blocks, blocks);
	for (i = 0; i < 256; ++i) {
		output[i] = blocks[keccak_address_translator(i)];
	}
}

// sha3_256 in circuit for an array of input blocks
void SHA3_256_Calculator::sha3_256(block output[], // we'll write 256 blocks to here as the output hash.
		const block input[], // the array of blocks to hash (each represents a bit)
		const size_t len) { // the length of "input"
	this->sha3_256(output, &input, &len);
}

// Calculate the sha3_256 of a bunch of blocks (essentially concatenates the arrays "inputs")
void SHA3_256_Calculator::sha3_256(Integer * output,// we'll write 256 bits to here as the output hash.
		const block ** inputs,// concatenate these to get the bitstring we're hashing.
		const size_t * input_sizes,// the size of each input array, please
		const size_t input_count) {// the number of arrays of blocks in "inputs".
	output->bits.resize(256);
	this->sha3_256(&(output->bits[0].bit), inputs, input_sizes, input_count);
}

// sha3_256 in circuit for an array of input blocks
void SHA3_256_Calculator::sha3_256(Integer * output,// we'll write 256 bits to here as the output hash.
		const block input[],// the array of blocks to hash (each represents a bit)
		const size_t len) {// the length of "input"
	output->bits.resize(256);
	this->sha3_256(&(output->bits[0].bit), input, len);
}

// Calculate the sha3_256 of a bunch of Integers (essentially concatenates the Integers "inputs")
void SHA3_256_Calculator::sha3_256(Integer * output,// we'll write 256 bits to here as the output hash.
		const Integer inputs[],// we'll concatenate these, and hash the result.
		const size_t input_count) {// the number of Integers in "inputs"
	output->bits.resize(256);
	this->sha3_256(&(output->bits[0].bit), inputs, input_count);
}


const std::string SHA3::LABEL = "SHA3";

SHA3::SHA3() : HashFunction(DIGEST_SIZE) {}

std::string SHA3::getLabel() {
	return LABEL;
}

void SHA3::digest(const uint8_t* msg, const size_t msg_len, uint8_t* out) {
	sha3_256(out, msg, msg_len);
}

void SHA3::digest(const Bit* msg, const size_t msg_len, Bit* out) {
	SHA3_256_Calculator().sha3_256(&out->bit, &msg->bit, msg_len);
}

void SHA3::digest(const Bit** msgs, const size_t* msg_lens, const size_t msg_count, Bit* out) {
	std::vector<const block*> in(msg_count);
	for (size_t i = 0; i < msg_count; ++i) {
		in[i] = &msgs[i]->bit;
	}
	SHA3_256_Calculator().sha3_256(&out->bit, in.data(), msg_lens, msg_count);
}
