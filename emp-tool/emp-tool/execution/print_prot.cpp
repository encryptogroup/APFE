#include "print_prot.h"
#include <emp-tool/execution/print_circ.h>

using namespace emp;

PrintProt::PrintProt(string _filename) : filename(_filename) {
	cast_circ_exec = static_cast<PrintCircExec*> (CircuitExecution::getCircExec());
}

void PrintProt::finalize() {
	auto z_index = cast_circ_exec->print_xor(0, 0); // get constant 0
	for (auto wid : output_wids) { // route all output wires to the end
		cast_circ_exec->print_xor(z_index, wid);
	}
	cast_circ_exec->finalize(n_input1, n_input2, n_output);
}

void PrintProt::feed(block * label, int party, const bool* b, int length) {
	if (party == PUBLIC) {
		for(int i = 0; i < length; ++i) {
			label[i] = cast_circ_exec->public_label(b[i]);
		}
	} else {
		for(int i = 0; i < length; ++i) {
			label[i] = cast_circ_exec->private_label(b[i]);
		}

		if (party == ALICE) {
			n_input1 += length;
		} else {
			n_input2 += length;
		}
	}
}

void PrintProt::reveal(bool*, int, const block * label, int length) {
	for (int i = 0; i < length; ++i) {
		output_wids.push_back(PrintCircExec::Wire(&label[i]).id);
	}
	n_output += length;
}

void emp::setup_print_prot(string filename) {
	CircuitExecution::setCircExec(new PrintCircExec(filename));
	ProtocolExecution::setProtExec(new PrintProt(filename));
}

void emp::finalize_print_prot() {
	PrintCircExec * cast_circ_exec = static_cast<PrintCircExec *> (CircuitExecution::unsetCircExec());
	PrintProt * cast_prot_exec = static_cast<PrintProt*> (ProtocolExecution::unsetProtExec());

	cast_prot_exec->finalize();

	delete cast_circ_exec;
	delete cast_prot_exec;
}
