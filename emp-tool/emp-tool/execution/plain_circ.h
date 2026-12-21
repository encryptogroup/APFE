#ifndef EMP_PLAIN_CIRC_EXEC_H__
#define EMP_PLAIN_CIRC_EXEC_H__

#include "emp-tool/execution/circuit_execution.h"
#include <string>
#include <fstream>

namespace emp {
class PlainCircExec: public CircuitExecution {
	private:
	const static unsigned long long P1 = 1;
	const static unsigned long long P0 = 2;
	const static unsigned long long S0 = 3;
	const static unsigned long long S1 = 4;

	bool print = false;
	block public_one, public_zero;
	uint64_t ands = 0;

	public:
	int64_t gid = 0;
	uint64_t gates = 0;
	std::ofstream fout;

	PlainCircExec(bool print, std::string filename);

	void finalize();
	bool is_public(const block & b, int party);
	block public_label(bool b) override;
	block and_gate(const block& a, const block& b) override;
	block and_gate(const block& label, const bool plain) override;
	block xor_gate(const block&a, const block& b) override;
	block private_label(bool b);
	bool get_value(block a);
	block not_gate(const block&a) override;
	uint64_t num_and() override;

	private:
	uint64_t compute_and(uint64_t a, uint64_t b);
	uint64_t compute_xor(uint64_t a, uint64_t b);
};
}
#endif
