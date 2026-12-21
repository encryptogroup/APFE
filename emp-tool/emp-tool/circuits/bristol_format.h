#ifndef EMP_BRISTOL_FORMAT_H__
#define EMP_BRISTOL_FORMAT_H__

#include "circuit_file.h"
#include "bit.h"

#include <cstddef>
#include <vector>
#include <fstream>

namespace emp {

class BristolFormat : public Circuit {
	private:
	std::ofstream fout;

	public:
	std::vector<size_t> gates;

	BristolFormat(size_t num_gate, size_t num_wire, size_t n1, size_t n2, size_t n3, size_t* gate_arr);
	BristolFormat(FILE * file);
	BristolFormat(const char * file);

	void to_file(const char * filename, const char * prefix);

	private:
	void from_file(FILE * f);
	void from_file(const char * file);

	public:
	void compute(Bit * out, const Bit * in1, const Bit * in2);
	void compute(block * out, const block * in1, const block * in2) const;
};

} // namespace emp

#endif // EMP_BRISTOL_FORMAT_H__
