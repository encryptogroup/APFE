#ifndef EMP_SCAM_UTILS_H__
#define EMP_SCAM_UTILS_H__

#include <cstddef>
#include <cstdint>

#include <array>
#include <vector>
#include <ostream>

#include <emp-tool/utils/prg.h>
#include "emp-tool/circuits/bit.h"

namespace emp {

/**
 * Container class for the secrets of the SCAM commitment scheme, i.e. the key and the randomness
 *
 * The class is derived from the std::array in order to store the secret values in one continuous memory range. In addition to that the memory can be handled in a familiar way, e.g. using methods like data() and size(). The specific values key and rand can be accessed via respective pointers into the array: key() and rand().
 */
template<size_t nonce_size, size_t key_size, size_t rand_size, size_t hash_size>
class _SCAM_Secret : public std::array<uint8_t, key_size + rand_size + nonce_size> {
	public:
	static size_t keySize() {return key_size;}
	static size_t randSize() {return rand_size;}
	static size_t nonceSize() {return nonce_size;}


	static size_t secretSize() {
		return key_size + rand_size + nonce_size;
	}

	static uint8_t* key(uint8_t* sec_ptr) {
		return sec_ptr;
	}

	static const uint8_t* key(const uint8_t* sec_ptr) {
		return sec_ptr;
	}

	static const Bit* key(const Bit* sec_ptr) {
		return sec_ptr;
	}

	static uint8_t* rand(uint8_t* sec_ptr) {
		return sec_ptr + key_size;
	}

	static const uint8_t* rand(const uint8_t* sec_ptr) {
		return sec_ptr + key_size;
	}

	static const Bit* rand(const Bit* sec_ptr) {
		return sec_ptr + key_size;
	}

	static uint8_t* nonce(uint8_t* sec_ptr) {
		return sec_ptr + key_size + rand_size;
	}

	static const uint8_t* nonce(const uint8_t* sec_ptr) {
		return sec_ptr + key_size + rand_size;
	}

	static const Bit* nonce(const Bit* sec_ptr) {
		return sec_ptr + 8 * (key_size + rand_size);
	}

	/**
	 * (Zero-)Initialize the array and setting the key and rand pointer correspondingly.
	 */
	_SCAM_Secret() : std::array<uint8_t, key_size + rand_size + nonce_size>() {}

	/**
	 * Freshly sample key and rand using PRG().random_data()
	 */
	void sample() {
		PRG().random_data(this->data(), this->size());
	}

	/**
	 * Getter method for the key-array of key_size elements allowing read/write access
	 *
	 * @return pointer to the first element of the key inside the data-vector
	 */
	uint8_t* key() {
		return key(this->data());
	}

	/**
	 * Getter method for the key-array of key_size elements allowing read-only access
	 *
	 * @return pointer to the first element of the key inside the data-vector
	 */
	const uint8_t* key() const {
		return key(this->data());
	}

	/**
	 * Getter method for the rand-array of rand_size elements allowing read/write access
	 *
	 * @return pointer to the first element of the randomness inside the data-vector
	 */
	uint8_t* rand() {
		return rand(this->rand());
	}

	/**
	 * Getter method for the rand-array of rand_size elements allowing read-only access
	 *
	 * @return pointer to the first element of the randomness inside the data-vector
	 */
	const uint8_t* rand() const {
		return rand(this->data());
	}

	/**
	 * Getter method for the nonce-array of nonce_size elements allowing read/write access
	 *
	 * @return pointer to the first element of the nonce inside the data-vector
	 */
	uint8_t* nonce() {
		return nonce(this->data());
	}

	/**
	 * Getter method for the nonce-array of nonce_size elements allowing read-only access
	 *
	 * @return pointer to the first element of the nonce inside the data-vector
	 */
	const uint8_t* nonce() const {
		return nonce(this->data());
	}

	/**
	 * Setter function for the key.
	 *
	 * @param key	array of size >= key_size containing the key to be set
	 */
	void setKey(const uint8_t* key) {
		std::memcpy(this->key(this->data()), key, key_size);
	}

	/**
	 * Setter function for the randomness
	 *
	 * @param rand	array of size >= rand_size containing the randomness to be set
	 */
	void setRand(const uint8_t* rand) {
		std::memcpy(this->rand(this->data()), rand, rand_size);
	}

	/**
	 * Setter function for the nonce
	 *
	 * @param nonce	array of size >= nonce_size containing the nonce to be set
	 */
	void setNonce(const uint8_t* nonce) {
		std::memcpy(this->nonce(this->data()), nonce, nonce_size);
	}
}; // class _SCAM_Secret

/**
 * Container class for the commitment of the SCAM commitment scheme (excluding the the nonce), i.e. the hash value and the cipher
 *
 * The class is derived from the std::vector (as the cipher size depends on the commitet message) in order to store the commitment values in one continuous memory range. In addition to that the memory can be handled in a familiar way, e.g. using methods like data() and size(). The specific values hash and cipher can be accessed via respective pointers into the array: hash() and cipher().
 */
template<size_t nonce_size, size_t key_size, size_t rand_size, size_t hash_size>
class _SCAM_Commitment : public std::vector<uint8_t> {
	public:
	static size_t commSize(size_t msg_size) {
		return hash_size + msg_size;
	}

	static uint8_t* hash(uint8_t* comm_ptr) {
		return comm_ptr;
	}

	static const uint8_t* hash(const uint8_t* comm_ptr) {
		return comm_ptr;
	}

	static Bit* hash(Bit* comm_ptr) {
		return comm_ptr;
	}

	static uint8_t* cipher(uint8_t* comm_ptr) {
		return comm_ptr + hash_size;
	}

	static const uint8_t* cipher(const uint8_t* comm_ptr) {
		return comm_ptr + hash_size;
	}

	static Bit* cipher(Bit* comm_ptr) {
		return comm_ptr + 8 * hash_size;
	}

	private:
	const size_t cipher_size; /*! cipher size in bytes (i.e. vector elements). This is equal to the size of the committed message */

	public:
	/**
	 * (Zero-)Initializing the vector and setting the hash and cipher pointers correspondingly
	 *
	 * @param cipher_size	size of the cipher (= size of the message to be committed to) in bytes
	 */
	_SCAM_Commitment(const size_t cipher_size) : std::vector<uint8_t>(hash_size + cipher_size), cipher_size(cipher_size) {}

	/**
	 * Copy Constructor
	 *
	 * @param obj	Commitment object to be copied
	 */
	_SCAM_Commitment(const _SCAM_Commitment& obj) : std::vector<uint8_t>(obj), cipher_size(obj.cipher_size) {}

	/**
	 * Assignment operator
	 *
	 * Copy the data of the underlying vector
	 */
	_SCAM_Commitment& operator=(const _SCAM_Commitment& c) {
		if (this != &c) {
			assert(this->size() == c.size());
			std::memcpy(this->data(), c.data(), this->size());
		}
		return *this;
	}

	/**
	 * Getter method for the hash-array of hash_size elements allowing read/write access
	 *
	 * @return pointer to the first element of the hash value inside the data-vector
	 */
	uint8_t* hash() {
		return hash(this->data());
	}

	/**
	 * Getter method for the hash-array of hash_size elements allowing read-only access
	 *
	 * @return pointer to the first element of the hash value inside the data-vector
	 */
	const uint8_t* hash() const {
		return hash(this->data());
	}

	/**
	 * Getter method for the cipher-array of cipherSize() elements allowing read/write access
	 *
	 * @return pointer to the first element of the cipher inside the data-vector
	 */
	uint8_t* cipher() {
		return cipher(this->data());
	}

	/**
	 * Getter method for the cipher-array of cipherSize() elements allowing read-only access
	 *
	 * @return pointer to the first element of the cipher inside the data-vector
	 */
	const uint8_t* cipher() const {
		return cipher(this->data());
	}

	/**
	 * Setter function for the hash value.
	 *
	 * @param hash_	array of size >= hash_size containing the hash value to be set
	 */
	void setHash(const uint8_t* hash) {
		std::memcpy(this->hash(this->data()), hash, hash_size);
	}

	/**
	 * Setter function for the cipher.
	 *
	 * @param cipher_	array of size >= cipherSize() containing the cipher to be set
	 */
	void setCipher(const uint8_t* cipher) {
		std::memcpy(this->cipher(this->data()), cipher, cipher_size);
	}

	/**
	 * The size of the cipher in bytes, i.e. number of elements in the vector, starting at cipher()
	 */
	size_t cipherSize() const {
		return cipher_size;
	}
}; // class _SCAM_Commitment

} // namespace emp

/**
 * Shift operator for SCAM::Secret designed to produce hexadecimal encoded output of all obj.data()
 *
 * Note, that obj.data() gets streamed byte-wise, s.t. an all zero byte will be encoded as "0" instead of "00"!
 */
template<size_t nonce_size, size_t key_size, size_t rand_size, size_t hash_size>
std::ostream& operator<<(std::ostream& os, const emp::_SCAM_Secret<nonce_size, key_size, rand_size, hash_size>& obj) {
	os << "0x";
	for (auto it : obj) {
		os << std::hex << static_cast<int>(it);
	}
	return os;
}

/**
 * Shift operator for SCAM::Commitment designed to produce hexadecimal encoded output of all obj.data()
 *
 * Note, that obj.data() gets streamed byte-wise, s.t. an all zero byte will be encoded as "0" instead of "00"!
 */
template<size_t nonce_size, size_t key_size, size_t rand_size, size_t hash_size>
std::ostream& operator<<(std::ostream& os, const emp::_SCAM_Commitment<nonce_size, key_size, rand_size, hash_size>& obj) {
	os << "0x";
	for (auto it : obj) {
		os << std::hex << static_cast<int>(it);
	}
	return os;
}

#endif // EMP_SCAM_UTILS_H__
