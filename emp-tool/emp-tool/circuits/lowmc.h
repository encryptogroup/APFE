#ifndef EMP_LOWMC_H__
#define EMP_LOWMC_H__

// LowMC implementation based on https://github.com/LowMC/lowmc

#include <cstdint>
#include <cassert>

#include <string>
#include <bitset>
#include <array>
#include <vector>
#include <fstream>
#include <iostream>

#include "bit.h"
#include "integer.h"
#include <emp-tool/circuits/bristol_format.h>
#include "emp-tool/utils/utils.h"

#ifndef EMP_CIRCUIT_PATH
#error "EMP_CIRCUIT_PATH is not defined (it is set by emp-tool/CMakeLists.txt)"
#endif

namespace emp {
	static const std::string LowMCInstantiation_path = std::string(macro_xstr(EMP_CIRCUIT_PATH)) + "lowmc_instantiations";

	template<
		size_t nrSBoxes = 49,	// number of S-Boxes (m)
		size_t blockSize = 256,	// Block size in bits (n)
		size_t keySize = 80,	// Key size in bits (k)
		size_t nrRounds = 12>	// number of rounds (r)
	class LowMCInstantiation {
		public:
		std::vector<std::vector<std::bitset<blockSize>>> Lmatrices; // nrRounds many blockSize x blockSize matrices
		std::vector<std::vector<std::bitset<keySize>>> Kmatrices; // nrRounds many blockSize x keySize matrices
		std::vector<std::bitset<blockSize>> roundconstants; // nrRounds many blockSize bits
		std::vector<std::vector<std::vector<uint8_t>>> Lindices; // nrRounds * blockSize/8 * blockSize 8-bit values

		LowMCInstantiation(std::string file_name = "", std::string idx_file_name = "") {
			Lmatrices.resize(nrRounds);
			Kmatrices.resize(nrRounds+1);
			roundconstants.resize(nrRounds);
			Lindices.resize(nrRounds);
			for (size_t r = 0; r < nrRounds; ++r) {
				Lmatrices[r].resize(blockSize);
				Kmatrices[r].resize(blockSize);
				Lindices[r].resize(blockSize/8);
				for (size_t i = 0; i < blockSize/8; ++i) {
					Lindices[r][i].resize(blockSize);
				}
			}
			Kmatrices[nrRounds].resize(blockSize);

			if (file_name == "") {
				file_name = LowMCInstantiation_path + "/lowmc_" + std::to_string(keySize) + "-" + std::to_string(blockSize);
			}

			std::ifstream is;
			is.open(file_name);
			if (!is.is_open()) {
				std::cout << "can't open file: '" << file_name << "'! Sample fresh LowMC instance instead" << std::endl << std::flush;
				sample();
			} else {
				// LinMatrices
				for (auto& mat: Lmatrices) {
					for (auto& row: mat) {
						is.read(reinterpret_cast<char*>(&row), blockSize/8);
					}
				}

				// KeyMatrices
				for (auto& mat: Kmatrices) {
					for (auto& row: mat) {
						is.read(reinterpret_cast<char*>(&row), keySize/8);
					}
				}

				// roundconstants
				for (auto& row: roundconstants) {
					is.read(reinterpret_cast<char*>(&row), blockSize/8);
				}
			}

			// Lindices
			if (idx_file_name == "") {
				idx_file_name = file_name + "_idx";
			}

			std::ifstream ifs;
			ifs.open(idx_file_name);
			if (ifs.is_open()) { // read from file
				for (auto& mat: Lindices) {
					for (auto& row: mat) {
						for (auto& it: row) {
							ifs.read(reinterpret_cast<char*>(&it), sizeof(uint8_t));
						}
					}
				}
			} else { // calculate from Lmatrices
				std::bitset<blockSize> mask((1 << 8) - 1); // first k-bits set to 1
				for (size_t r = 0; r < nrRounds; ++r) {
					for (size_t i = 0; i < blockSize/8; ++i) {
						for (size_t j = 0; j < blockSize; ++j) {
							Lindices[r][i][j] = ((Lmatrices[r][j] >> (i*8)) & mask).to_ulong();
						}
					}
				}
			}
		}

		private:
		static LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* _singleton;

		public:
		static LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* singleton() {
			if (_singleton == nullptr) {
				_singleton = new LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>();
			}
			return _singleton;
		}

		/**
		 * from https://github.com/LowMC/lowmc
		 */
		void sample() {
			// Create Lmatrices
			Lmatrices.clear();
			for (unsigned r = 0; r < nrRounds; ++r) {
				// Create matrix
				std::vector<std::bitset<blockSize>> mat;
				// Fill matrix with random bits
				do {
					mat.clear();
					for (unsigned i = 0; i < blockSize; ++i) {
						mat.push_back(getrandblock());
					}
					// Repeat if matrix is not invertible
				} while (rank_of_Matrix(mat) != blockSize );
				Lmatrices.push_back(mat);
			}

			// Create roundconstants
			roundconstants.clear();
			for (unsigned r = 0; r < nrRounds; ++r) {
				roundconstants.push_back(getrandblock());
			}

			// Create KeyMatrices
			Kmatrices.clear();
			for (unsigned r = 0; r <= nrRounds; ++r) {
				// Create matrix
				std::vector<std::bitset<keySize>> mat;
				// Fill matrix with random bits
				do {
					mat.clear();
					for (unsigned i = 0; i < blockSize; ++i) {
						mat.push_back(getrandkeyblock());
					}
					// Repeat if matrix is not of maximal rank
				} while (rank_of_Matrix_Key(mat) < std::min(blockSize, keySize));
				Kmatrices.push_back(mat);
			}

			return;
		}


		/////////////////////////////
		// Binary matrix functions //
		/////////////////////////////

		/**
		 * from https://github.com/LowMC/lowmc
		 */
		unsigned rank_of_Matrix(const std::vector<std::bitset<blockSize>> matrix) {
			std::vector<std::bitset<blockSize>> mat; //Copy of the matrix
			for (auto u : matrix) {
				mat.push_back(u);
			}
			unsigned size = mat[0].size();
			//Transform to upper triangular matrix
			unsigned row = 0;
			for (unsigned col = 1; col <= size; ++col) {
				if ( !mat[row][size-col] ) {
					unsigned r = row;
					while (r < mat.size() && !mat[r][size-col]) {
						++r;
					}
					if (r >= mat.size()) {
						continue;
					} else {
						auto temp = mat[row];
						mat[row] = mat[r];
						mat[r] = temp;
					}
				}
				for (unsigned i = row+1; i < mat.size(); ++i) {
					if ( mat[i][size-col] ) mat[i] ^= mat[row];
				}
				++row;
				if (row == size) break;
			}
			return row;
		}

		/**
		 * from https://github.com/LowMC/lowmc
		 */
		unsigned rank_of_Matrix_Key (const std::vector<std::bitset<keySize>> matrix) {
			std::vector<std::bitset<keySize>> mat; //Copy of the matrix
			for (auto u : matrix) {
				mat.push_back(u);
			}
			unsigned size = mat[0].size();
			//Transform to upper triangular matrix
			unsigned row = 0;
			for (unsigned col = 1; col <= size; ++col) {
				if ( !mat[row][size-col] ) {
					unsigned r = row;
					while (r < mat.size() && !mat[r][size-col]) {
						++r;
					}
					if (r >= mat.size()) {
						continue;
					} else {
						auto temp = mat[row];
						mat[row] = mat[r];
						mat[r] = temp;
					}
				}
				for (unsigned i = row+1; i < mat.size(); ++i) {
					if ( mat[i][size-col] ) mat[i] ^= mat[row];
				}
				++row;
				if (row == size) break;
			}
			return row;
		}

		/**
		 * from https://github.com/LowMC/lowmc
		 */
		std::bitset<blockSize> getrandblock() {
			std::bitset<blockSize> tmp = 0;
			for (unsigned i = 0; i < blockSize; ++i) tmp[i] = getrandbit();
			return tmp;
		}

		/**
		 * from https://github.com/LowMC/lowmc
		 */
		std::bitset<keySize> getrandkeyblock () {
			std::bitset<keySize> tmp = 0;
			for (unsigned i = 0; i < keySize; ++i) tmp[i] = getrandbit();
			return tmp;
		}

		/**
		 * from https://github.com/LowMC/lowmc
		 */
		// Uses the Grain LSFR as self-shrinking generator to create pseudorandom bits
		// Is initialized with the all 1s state
		// The first 160 bits are thrown away
		bool getrandbit () {
			static std::bitset<80> state; //Keeps the 80 bit LSFR state
			bool tmp = 0;
			//If state has not been initialized yet
			if (state.none ()) {
				state.set (); //Initialize with all bits set
				//Throw the first 160 bits away
				for (unsigned i = 0; i < 160; ++i) {
					//Update the state
					tmp =  state[0] ^ state[13] ^ state[23]
					^ state[38] ^ state[51] ^ state[62];
					state >>= 1;
					state[79] = tmp;
				}
			}
			//choice records whether the first bit is 1 or 0.
			//The second bit is produced if the first bit is 1.
			bool choice = false;
			do {
				//Update the state
				tmp =  state[0] ^ state[13] ^ state[23]
				^ state[38] ^ state[51] ^ state[62];
				state >>= 1;
				state[79] = tmp;
				choice = tmp;
				tmp =  state[0] ^ state[13] ^ state[23]
				^ state[38] ^ state[51] ^ state[62];
				state >>= 1;
				state[79] = tmp;
			} while (! choice);
			return tmp;
		}
	}; // class LowMCInstantiation

	template<size_t, size_t, size_t, size_t>
	class LowMC_circuit;

	template<
		size_t nrSBoxes,
		size_t blockSize,
		size_t keySize,
		size_t nrRounds>
	LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>::_singleton = nullptr;

	template<
		size_t nrSBoxes = 49,	// number of S-Boxes
		size_t blockSize = 256,	// Block size in bits
		size_t keySize = 80,	// Key size in bits
		size_t nrRounds = 12>	// number of rounds
	class LowMC_local {
		friend class LowMC_circuit<nrSBoxes,blockSize,keySize,nrRounds>;

		public:
		typedef std::bitset<blockSize> datablock;
		typedef std::bitset<keySize> keyblock;

		template<size_t len>
		void to_bitset(const uint8_t* in, std::bitset<len>& out) {
			for (size_t i = 0; i < len; ++i) {
				out[i] = in[i / 8] & (1 << (i % 8));
			}
		}

		template<size_t len>
		void to_intarr(const std::bitset<len>& in, uint8_t* out) {
			// set out = 0 (byte by byte)
			for (size_t i = 0; i < len / 8; ++i) {
				out[i] = 0;
			}

			// copy in to out (bit by bit)
			for (size_t i = 0; i < len; ++i) {
				out[i / 8] |= (in[i] << (i % 8));
			}
		}

		private:
		const size_t identitySize = blockSize - 3 * nrSBoxes; // size of the identity part in the Sbox layer

		const std::array<unsigned, 8> Sbox = {0x00, 0x01, 0x03, 0x06, 0x07, 0x04, 0x05, 0x02};
		const std::array<unsigned, 8> invSbox = {0x00, 0x01, 0x07, 0x02, 0x05, 0x06, 0x03, 0x04};

		const LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* inst;
		std::vector<datablock> roundkeys;

		public:
		LowMC_local(const keyblock& key = keyblock(0), const LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* instantiation = nullptr) {
			inst = instantiation;
			if (inst == nullptr) {
				inst = LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>::singleton();
			}
			keyschedule(key);
		}

		LowMC_local(const uint8_t* key = nullptr, const LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* instantiation = nullptr) {
			inst = instantiation;
			if (inst == nullptr) {
				inst = LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>::singleton();
			}

			if (key == nullptr) {
				keyschedule(keyblock(0));
			} else {
				keyblock k;
				to_bitset(key, k);
				keyschedule(k);
			}
		}

		datablock encrypt(const datablock& message) {
			datablock c = message ^ roundkeys[0];
			for (unsigned r = 1; r <= nrRounds; ++r) {
				c = Substitution(c);									// S-box layer
				c = MatrixMultiplicationGF2(inst->Lmatrices[r-1], c);	// linear layer
				c ^= inst->roundconstants[r-1];							// constant addition
				c ^= roundkeys[r];										// key addition
			}
			return c;
		}

		void encrypt(const uint8_t* msg, uint8_t* out) {
			datablock m;
			to_bitset(msg, m);
			to_intarr(encrypt(m), out);
		}

		void encrypt(uint8_t* state) {
			datablock m;
			to_bitset(state, m);
			to_intarr(encrypt(m), state);
		}

		private:
		datablock Substitution(const datablock message) {
			datablock temp = 0;
			temp ^= (message >> 3 * nrSBoxes);
			for (unsigned i = 1; i <= nrSBoxes; ++i) {
				temp <<= 3;
				temp ^= Sbox[((message >> 3 * (nrSBoxes - i)) & datablock(0x7)).to_ulong()];
			}
			return temp;
		}

		template<size_t dim>
		datablock MatrixMultiplicationGF2(const std::vector<std::bitset<dim>> mat, const std::bitset<dim>& vec) {
			datablock tmp = 0;
			for (unsigned i = 0; i < blockSize; ++i) {
				tmp [i] = (vec & mat[i]).count() % 2;
			}
			return tmp;
		}

		void keyschedule (const keyblock& key) {
			roundkeys.clear();
			for (unsigned r = 0; r <= nrRounds; ++r) {
				roundkeys.push_back(MatrixMultiplicationGF2(inst->Kmatrices[r], key));
			}
		}
	}; // class LowMC_local

	template<
		size_t nrSBoxes = 49,	// number of S-Boxes (m)
		size_t blockSize = 256,	// Block size in bits (n)
		size_t keySize = 80,	// Key size in bits (k)
		size_t nrRounds = 12>	// number of rounds (r)
	class LowMC_circuit {
		private:
		const LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>* inst;
		std::vector<std::vector<Bit>> roundkeys; // nrRounds +1

		static const size_t k4R = 8;
		std::vector<size_t> grayCode;
		std::vector<size_t> grayCodeInc;

		void FourRussiansSetup() {
			// build grayCode
			grayCode.resize(1 << k4R);
			grayCode[0] = 0;
			grayCodeInc.resize((1 << k4R) - 1);
			for (size_t i = 1; i < (1 << k4R); ++i) {
				grayCode[i] = i ^ (i >> 1);

				// find bit position grayCodeInc[i-1] that changes between grayCode[i-1] to grayCode[i]
				size_t diff = grayCode[i-1] ^ grayCode[i]; // only the changing bit equals 1
				grayCodeInc[i-1] = 0; // zero-index the bit position
				// go from LSB to MSB until the correct position is found, i.e. val & diff == 0
				for (size_t val = 1; (val & diff) == 0; val <<= 1) {
					++grayCodeInc[i-1];
				}
			}
		}

		// matrix * vector multiplication: out = mat * vec
		// out must be zero initialized
		template<size_t n_rows, size_t n_cols>
		void MatrixMultiplicationGF2_FourRussians(const std::vector<std::bitset<n_cols>>& mat, const Bit* vec, std::vector<Bit>& out) {
			assert(mat.size() == n_rows);
			//assert(vec.size() == n_cols);
			assert(out.size() == n_rows);

			static std::vector<Bit> lut(1 << k4R);
			static std::bitset<n_cols> mask((1 << k4R) - 1); // first k-bits set to 1

			lut[0] = Bit(false, PUBLIC); // all zero entry lut[0] is known to be zero

			for (size_t i = 0; i < n_cols/k4R; ++i) { // for each vertical 'stripe'
				for (size_t j = 1; j < (1 << k4R); ++j) { // fill lut for each possible k-bit value
					lut[grayCode[j]] = lut[grayCode[j - 1]] ^ vec[i * k4R + grayCodeInc[j - 1]];
				}

				// look up the i-th k-bit string from the j-th row of mat
				for (size_t j = 0; j < n_rows; ++j) { // for each row of the result vector
					// move i-th k-bit sequence to the right, then apply mask to clear the bits before that k-bit sequence.
					size_t idx = ((mat[j] >> (i*k4R)) & mask).to_ulong();
					out[j] ^= lut[idx];
				}
			}
		}

		// matrix * vector multiplication: out = mat * vec
		// out must be zero initialized
		template<size_t n_rows, size_t n_cols>
		void MatrixMultiplicationGF2_FourRussians(const std::vector<std::vector<uint8_t>>& idx, const Bit* vec, std::vector<Bit>& out) {
			//assert(vec.size() == n_cols);
			//assert(out.size() == n_rows);

			static std::vector<Bit> lut(1 << k4R);
			static std::bitset<n_cols> mask((1 << k4R) - 1); // first k-bits set to 1

			lut[0] = Bit(false, PUBLIC); // all zero entry lut[0] is known to be zero

			for (size_t i = 0; i < n_cols/k4R; ++i) { // for each vertical 'stripe'
				for (size_t j = 1; j < (1 << k4R); ++j) { // fill lut for each possible k-bit value
					lut[grayCode[j]] = lut[grayCode[j - 1]] ^ vec[i * k4R + grayCodeInc[j - 1]];
				}

				// look up the i-th k-bit string from the j-th row of mat
				for (size_t j = 0; j < n_rows; ++j) { // for each row of the result vector
					out[j] ^= lut[idx[i][j]];
				}
			}
		}

		void KeySchedule(const Bit* key) {
			roundkeys.resize(nrRounds+1);
			if (key == nullptr) { // use all-zero key
				for (size_t r = 0; r < nrRounds + 1; ++r) {
					roundkeys[r].resize(blockSize, Bit(false, PUBLIC));
				}
			} else {
				for (size_t r = 0; r < nrRounds + 1; ++r) {
					roundkeys[r].resize(blockSize, Bit(false, PUBLIC));
					MatrixMultiplicationGF2_FourRussians<blockSize, keySize>(inst->Kmatrices[r], key, roundkeys[r]);
				}
			}
		}

		public:
		LowMC_circuit(const std::vector<Bit>& key = Integer(keySize, 0).bits, const LowMCInstantiation<nrSBoxes, blockSize, keySize, nrRounds>* instantiation = nullptr) {
			assert(key.size() == keySize);

			inst = instantiation;
			if (inst == nullptr) {
				inst = LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>::singleton();
			}

			FourRussiansSetup();
			KeySchedule(key.data());
		}

		LowMC_circuit(const Bit* key, const LowMCInstantiation<nrSBoxes, blockSize, keySize, nrRounds>* instantiation = nullptr) {
			// assert(key.size() == keySize);

			inst = instantiation;
			if (inst == nullptr) {
				inst = LowMCInstantiation<nrSBoxes,blockSize,keySize,nrRounds>::singleton();
			}

			FourRussiansSetup();
			KeySchedule(key);
		}

		LowMC_circuit(const LowMC_local<nrSBoxes,blockSize,keySize,nrRounds>& lowmc_local, int party = PUBLIC) {
			inst = lowmc_local.inst;

			// KeySchedule
			roundkeys.resize(nrRounds+1);
			for (size_t r = 0; r < nrRounds + 1; ++r) {
				roundkeys[r].reserve(blockSize);
				for (size_t i = 0; i < blockSize; ++i) {
					roundkeys[r].push_back(Bit(lowmc_local.roundkeys[r][i], party));
				}
			}

			FourRussiansSetup();
		}

		void print_state(const std::vector<Bit> state) {
			Integer Int(state);
			bool* out = new bool[state.size()];
			Int.revealBools(out, PUBLIC);

			for (size_t i = 0; i < state.size(); ++i) {
				std::cout << (out[i] ? "1" : "0");
			}
			std::cout << std::endl;

			delete[] out;
		}

		void encrypt(Bit* state) { // inplace encryption
			KeyAddition(0, state);
			for (size_t r = 1; r <= nrRounds; ++r) {
				SBoxLayer(state);
				LinearLayer(r, state);
				ConstantAddition(r, state);
				KeyAddition(r, state);
			}
		}

		void encrypt(const Bit* msg, Bit* out) {
			std::memcpy(out, msg, blockSize * sizeof(Bit)); // out = msg
			encrypt(out);
		}

		void encrypt(const std::vector<Bit>& msg, std::vector<Bit>& out) {
			assert(msg.size() == blockSize);
			assert(out.size() == blockSize);

			encrypt(msg.data(), out.data());
		}

		const std::vector<std::vector<Bit>>& getRoundKeys() const {
			return roundkeys;
		}

		private:
		void SBox(Bit& a, Bit& b, Bit& c) {
			Bit d = a ^ (b & c);
			Bit e = a ^ b ^ (a & c);
			c = a ^ b ^ c ^ (a & b);
			b = e;
			a = d;
		}

		void SBoxLayer(Bit* block) {
			// assert(block.size() == blockSize);
			for (size_t i = 0; i < nrSBoxes * 3; i += 3) {
				SBox(block[i+2], block[i+1], block[i]); // reversed order to match implementation from lowmc-repo
			}
		}

		// state must be of size blockSize
		void LinearLayer(size_t round, Bit* state) {
			std::vector<Bit> tmp_state(blockSize, Bit(false, PUBLIC));
			MatrixMultiplicationGF2_FourRussians<blockSize, blockSize>(inst->Lindices[round - 1], state, tmp_state);
			std::memcpy(state, tmp_state.data(), blockSize * sizeof(Bit));
		}

		void ConstantAddition(size_t round, Bit* block) {
			// assert(block.size() == blockSize);
			for (size_t i = 0; i < blockSize; ++i) {
				if (inst->roundconstants[round - 1][i]) {
					block[i] = !block[i];
				}
			}
		}

		void KeyAddition(size_t round, Bit* block) {
			// assert(block.size() == blockSize);
			for (size_t i = 0; i < blockSize; ++i) {
				block[i] ^= roundkeys[round][i];
			}
		}
	}; // class LowMC_circuit

	template<
		size_t nrSBoxes = 49,	// number of S-Boxes (m)
		size_t blockSize = 256,	// Block size in bits (n)
		size_t keySize = 80,	// Key size in bits (k)
		size_t nrRounds = 12>	// number of rounds (r)
	class LowMC_bristol {
		private:
		std::vector<Bit> roundkeys; // nrRounds +1
		BristolFormat bf;

		void KeySchedule(const Bit* key, std::string file_prefix) {
			roundkeys.resize((nrRounds+1)*blockSize, Bit(false, PUBLIC));
			BristolFormat ks((file_prefix + "_keyschedule.txt").c_str());
			ks.compute(roundkeys.data(), key, nullptr);
		}

		public:
		LowMC_bristol(const std::vector<Bit>& key = Integer(keySize, 0).bits, std::string file_prefix = LowMCInstantiation_path + "/../bristol_format/lowmc_" + std::to_string(keySize) + "-" + std::to_string(blockSize)) : bf((file_prefix + "_blockcipher.txt").c_str()) {
			assert(key.size() == keySize);
			KeySchedule(key.data(), file_prefix);
		}

		LowMC_bristol(const Bit* key, std::string file_prefix = LowMCInstantiation_path + "/../bristol_format/lowmc_" + std::to_string(keySize) + "-" + std::to_string(blockSize)) : bf((file_prefix + "_blockcipher.txt").c_str()) {
			// assert(key.size() == keySize);
			KeySchedule(key, file_prefix);
		}

		void print_state(const std::vector<Bit> state) {
			Integer Int(state);
			bool* out = new bool[state.size()];
			Int.revealBools(out, PUBLIC);

			for (size_t i = 0; i < state.size(); ++i) {
				std::cout << (out[i] ? "1" : "0");
			}
			std::cout << std::endl;

			delete[] out;
		}

		void encrypt(Bit* state) { // inplace encryption
			bf.compute(state, roundkeys.data(), state);
		}

		void encrypt(const Bit* msg, Bit* out) {
			bf.compute(out, roundkeys.data(), msg);
		}

		void encrypt(const std::vector<Bit>& msg, std::vector<Bit>& out) {
			assert(msg.size() == blockSize);
			assert(out.size() == blockSize);

			bf.compute(out.data(), roundkeys.data(), msg.data());
		}
	}; // class LowMC_bristol


} // namespace emp

#endif // EMP_LOWMC_H__
