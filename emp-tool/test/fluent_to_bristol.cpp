#include "emp-tool/emp-tool.h"

using namespace emp;

int main(int argc, char** argv) {
	if (argc < 2) {
		std::cout << "missing file name" << std::endl;
		return 0;
	}

	std::string filename(argv[1]);
	FluentFormat circuit(filename + ".spfe");

	setup_print_prot(filename + "_bristol.txt");

	std::vector<Bit> prog(circuit.input1Size());
	FluentFormat::read_programming_file(filename + ".spfe.prog", prog.data(), ALICE);

	std::vector<Bit> input(circuit.input2Size());
	Bit::batch_init(input, 0, BOB);

	std::vector<Bit> output(circuit.outputSize()); // zero-initialized for PUBLIC

	circuit.compute((block*)output.data(), (block*)prog.data(), (block*)input.data());

	for (auto& it : output) {
		it.reveal();
	}

	finalize_print_prot();
}
