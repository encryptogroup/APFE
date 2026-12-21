#ifndef EMP_BRISTOL_FASHION_H__
#define EMP_BRISTOL_FASHION_H__

#include "circuit_file.h"
#include "bit.h"

#include <vector>

namespace emp {

class BristolFashion : public Circuit {
	public:
	std::vector<int> gates;

	BristolFashion(FILE * file);
	BristolFashion(const char * file);

	void from_file(FILE * f);
	void from_file(const char * file);

	void compute(Bit * out, const Bit * in);
	void compute(block * out, const block * in, const block* = nullptr) const;
};

} // namespace emp

#endif // EMP_BRISTOL_FASHION_H__
