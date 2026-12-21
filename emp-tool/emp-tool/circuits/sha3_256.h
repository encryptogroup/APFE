#ifndef EMP_SHA3_256_HPP__
#define EMP_SHA3_256_HPP__

#include "emp-tool/execution/circuit_execution.h"
#include "emp-tool/execution/protocol_execution.h"
#include "emp-tool/utils/block.h"
#include "emp-tool/circuits/bit.h"
#include "emp-tool/circuits/integer.h"
#include "emp-tool/circuits/bristol_fashion.h"
#include "hash_function.h"
#include <stdio.h>
#include <fstream>
#include <memory>

#include <openssl/evp.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>


extern unsigned int emp_tool_circuits_files_bristol_fashion_Keccak_f_txt_len;
extern unsigned char emp_tool_circuits_files_bristol_fashion_Keccak_f_txt[];
namespace emp {

// Calculate the sha3 hash of arbitrary bytes in memory using OpenSSL.
// (length refers to the number of elements of type T in the array "input".
// Beware: ensure the array "output" can hold at least 32 bytes.
// returns 0 if all went well, negative numbers otherwise.
template<typename T>
int sha3_256(uint8_t * output, const T * input, const size_t length = 1) {
	EVP_MD_CTX * mdctx;
	const EVP_MD * algo = EVP_sha3_256();

	if ((mdctx = EVP_MD_CTX_create()) == NULL) {
		std::cerr << "Error in EVP_MD_CTX_create()\n" << std::flush;
		return -1;
	}
	// initialize digest engine
	if (EVP_DigestInit_ex(mdctx, algo, NULL) != 1) { // returns 1 if successful
		std::cerr << "Error in EVP_DigestInit_ex(mdctx, algo, NULL)\n" << std::flush;
		EVP_MD_CTX_destroy(mdctx);
		return -2;
	}
	// provide data to digest engine
	if (EVP_DigestUpdate(mdctx, (const uint8_t *) input, length * sizeof(T)) != 1) {
		std::cerr << "Error in EVP_DigestUpdate(mdctx, (const uint8_t *) input, length * sizeof(T))\n" << std::flush;
		EVP_MD_CTX_destroy(mdctx);
		return -3;
	}

	unsigned int digest_len = EVP_MD_size(algo);

	// produce digest
	if (EVP_DigestFinal_ex(mdctx, output, &digest_len) != 1) { // returns 1 if successful
		std::cerr << "Error in EVP_DigestFinal_ex(mdctx, output, &digest_len)\n" << std::flush;
		EVP_MD_CTX_destroy(mdctx);
		return -4;
	}

	EVP_MD_CTX_destroy(mdctx);
	return 0;
}


// Make one of these for calculating SHA3-256 hashes in circuit.
// Note that it does some setup at constructor time, so we can avoid doing that every time we hash.
// There is some internal state used during each hash, so don't try to use the same object in 2 threads simultaneously: just make multiple objects.
class SHA3_256_Calculator {
	public:
	block blocks[1600]; // internal state used during hash. Probably easier to only allocate once.
	block zero, one; // useful constants set at constructor time
	std::unique_ptr<BristolFashion> keccak_f; // ensures keccak_f is deleted when this is deleted.

	// Sets up BristolFashion circuit for calculating Keccak_f, and allocates some space and constants.
	SHA3_256_Calculator();

	// The Keccak circuit uses different endianness, so this calculates "equivalent" addresses (in bits).
	size_t keccak_address_translator(size_t i);

	// Calculate the sha3_256 of a bunch of blocks (essentially concatenates the arrays "inputs")
	void sha3_256(block output[], // we'll write 256 blocks to here
			const block ** inputs, // concatenate these to get the bitstring we're hashing.
			const size_t * input_sizes, // the size of each input array, please
			const size_t input_count = 1); // the number of arrays of blocks in "inputs".

	// Calculate the sha3_256 of a bunch of Integers (essentially concatenates the Integers "inputs")
	void sha3_256(block output[], // we'll write 256 blocks to here as the output hash.
			const Integer inputs[], // we'll concatenate these, and hash the result.
			const size_t input_count = 1); // the number of Integers in "inputs"

	// sha3_256 in circuit for an array of input blocks
	void sha3_256(block output[], // we'll write 256 blocks to here as the output hash.
			const block input[], // the array of blocks to hash (each represents a bit)
			const size_t len); // the length of "input"

	// Calculate the sha3_256 of a bunch of blocks (essentially concatenates the arrays "inputs")
	void sha3_256(Integer * output,// we'll write 256 bits to here as the output hash.
			const block ** inputs,// concatenate these to get the bitstring we're hashing.
			const size_t * input_sizes,// the size of each input array, please
			const size_t input_count = 1); // the number of arrays of blocks in "inputs".

	// sha3_256 in circuit for an array of input blocks
	void sha3_256(Integer * output,// we'll write 256 bits to here as the output hash.
			const block input[],// the array of blocks to hash (each represents a bit)
			const size_t len); // the length of "input"

	// Calculate the sha3_256 of a bunch of Integers (essentially concatenates the Integers "inputs")
	void sha3_256(Integer * output,// we'll write 256 bits to here as the output hash.
			const Integer inputs[],// we'll concatenate these, and hash the result.
			const size_t input_count = 1); // the number of Integers in "inputs"
}; // class SHA3_256_Calculator

class SHA3 : public HashFunction {
	public:
	static const size_t DIGEST_SIZE = 32; // bytes
	static const std::string LABEL;

	SHA3();
	virtual std::string getLabel() override;
	virtual void digest(const uint8_t* msg, const size_t msg_len, uint8_t* out) override;
	virtual void digest(const Bit* msg, const size_t msg_len, Bit* out) override;
	virtual void digest(const Bit** msgs, const size_t* msg_lens, const size_t msg_count, Bit* out) override;
}; // class SHA3

}
#endif
