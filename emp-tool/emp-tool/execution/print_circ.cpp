#include "print_circ.h"
#include <cstdint>
#include <emp-tool/utils/block.h>
#include <fstream>

using namespace emp;

void PrintCircExec::count_public() {
	//++n_public;
}

PrintCircExec::PrintCircExec(std::string filename) {
	this->filename = filename;
	fout.open(filename);
	fout << std::string(200, ' ') << std::endl; // add white space to overwrite by finalize()
}

void PrintCircExec::finalize(uint64_t n_input1, uint64_t n_input2, uint64_t n_output) {
	fout.close();

	uint64_t n_gates = n_and + n_xor + n_inv;
	uint64_t n_wires = wid + 1;

	std::fstream fs(filename, std::fstream::in | std::fstream::out);
	fs << n_gates << " " << n_wires << std::endl;
	fs << n_input1 << " " << n_input2 << " " << n_output << std::endl;
	fs.close();

	// std::cout << "n_input1 = " << n_input1 << std::endl;
	// std::cout << "n_input2 = " << n_input2 << std::endl;
	// std::cout << "n_output = " << n_output << std::endl;
	// std::cout << "n_gates = " << n_gates << " (" << n_and << " ANDs + " << n_xor << " XORs + " << n_inv << " NOTs)" << std::endl;
	// std::cout << "n_wires = " << n_wires << std::endl;
	//std::cout << "n_public = " << n_public << std::endl;
}

block PrintCircExec::private_label(bool b) {
	return Wire(secret_val, ++wid).to_block();
}

block PrintCircExec::public_label(bool b) {
	return Wire(b).to_block();
}

uint64_t PrintCircExec::print_and(uint64_t id_a, uint64_t id_b) {
	++n_and;
	++wid;
	// fout << "A " << id_a << " " << id_b << " " << wid << std::endl;
	fout << "2 1 " << id_a << " " << id_b << " " << wid << " AND" << std::endl;
	return wid;
}

block PrintCircExec::and_gate(const block& a, const block& b) {
	Wire wa(&a);
	Wire wb(&b);
	Wire out;

	if (!wa.is_public() and !wb.is_public()) {
		out = Wire(secret_val, print_and(wa.id, wb.id));
	} else {
		count_public();
		if (wa.is_public() and wb.is_public()) {
			out = Wire(wa.value and wb.value);
		} else if (wa.value == public_one) {
			out = wb;
		} else if (wb.value == public_one) {
			out = wa;
		} else { // wa = 0 or wb = 0
			out = Wire(false);
		}
	}

	return out.to_block();
}

block PrintCircExec::and_gate(const block& label, const bool plain) {
	Wire wa(&label);
	Wire wb(plain);
	count_public();

	auto out_id = print_and(wa.id, wb.id);
	return Wire(secret_val, out_id).to_block();
}

uint64_t PrintCircExec::print_xor(uint64_t id_a, uint id_b) {
	++n_xor;
	++wid;
	// fout << "X " << id_a << " " << id_b << " " << wid << std::endl;
	fout << "2 1 " << id_a << " " << id_b << " " << wid << " XOR" << std::endl;
	return wid;
}

block PrintCircExec::xor_gate(const block&a, const block& b) {
	Wire wa(&a);
	Wire wb(&b);
	Wire out;

	if (!wa.is_public() and !wb.is_public()) {
		out = Wire(secret_val, print_xor(wa.id, wb.id));
	} else { // wa.is_public() or wb.is_public()
		count_public();
		if (wa.is_public() and wb.is_public()) {
			out = Wire(wa.value xor wb.value);
		} else if (wa.is_public()) {
			out = wa.value ? Wire(secret_val, print_not(wb.id)) : wb;
		} else { // wb.is_public()
			out = wb.value ? Wire(secret_val, print_not(wa.id)) : wa;
		}
	}

	return out.to_block();
}

uint64_t PrintCircExec::print_not(uint64_t id) {
	++n_inv;
	++wid;
	// fout << "N " << id << " " << wid << std::endl;
	fout << "1 1 " << id << " " << wid << " INV" << std::endl;
	return wid;
}

block PrintCircExec::not_gate(const block&a) {
	Wire w(&a);
	Wire out;

	if (!w.is_public()) {
		out = Wire(secret_val, print_not(w.id));
	} else {
		count_public();
		out = Wire(not w.value);
	}

	return out.to_block();
}

uint64_t PrintCircExec::num_and() {
	return n_and;
}
