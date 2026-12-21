#include "emp-sh2pc/dual_execution.h"

static const std::string emp_circuit_path = macro_xstr(EMP_CIRCUIT_PATH);
static const std::string file = emp_circuit_path + "/bristol_format/AES-non-expanded.txt";

int port, party;

using namespace emp;

int main(int argc, char** argv) {
	parse_party_and_port(argv, &party, &port);
	NetIO* io = new NetIO(party == ALICE ? nullptr : "127.0.0.1", port);

	auto start = clock_start();

	emp::DualExecution de(io, party);

	std::vector<uint8_t> a(16);
	std::vector<uint8_t> b(16);
	std::vector<uint8_t> res(16);

	if (party == ALICE) { // LSB seems to be the first one LSB <=> front()
		// only ALICE knows her input
		a.front() = 2;
	} else if (party == BOB) {
		// only BOB knows his input
		b.front() = 3;
	}

	BristolFormat cf(file.c_str());
	bool success = de.eval_circuit(&cf, a.data(), b.data(), res.data());

	std::cout << time_from(start) << " " << party << " 0x";
	for (auto it: res) {
		std::cout << std::hex << static_cast<int>(it);
	}
	std:: cout << " " << (success ? "success" : "failed") << std::endl;

	return 0;
}
