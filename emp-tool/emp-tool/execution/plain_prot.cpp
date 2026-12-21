#include "plain_prot.h"

using namespace emp;

PlainProt::PlainProt(bool _print, string _filename) : print(_print), filename(_filename) {
	cast_circ_exec = static_cast<PlainCircExec *> (CircuitExecution::getCircExec());
}

void PlainProt::finalize() {
	if(print) {
		std::fstream fout(filename, std::fstream::in | std::fstream::out);
		fout << cast_circ_exec->gates << " " << cast_circ_exec->gid << std::endl;
		fout << n1 << " " << n2 << " " << n3 << std::endl;
		fout.close();
	}
}

void PlainProt::feed(block * label, int party, const bool* b, int length) {
	if (party == PUBLIC) {
		for(int i = 0; i < length; ++i) {
			label[i] = cast_circ_exec->public_label(b[i]);
		}
		return;
	}

	for(int i = 0; i < length; ++i) {
		label[i] = cast_circ_exec->private_label(b[i]);
	}

	if (party == ALICE) {
		n1+=length;
	} else {
		n2+=length;
	}
}

void PlainProt::reveal(bool* b, int party, const block * label, int length) {
	for (int i = 0; i < length; ++i) {
		uint64_t *arr = (uint64_t*) (&label[i]);
		output_vec.push_back(arr[1]);
		b[i] = cast_circ_exec->get_value(label[i]);
	}
	n3+=length;
}

void emp::setup_plain_prot(bool print, string filename) {
	CircuitExecution::setCircExec(new PlainCircExec(print, filename));
	ProtocolExecution::setProtExec(new PlainProt(print, filename));
}

void emp::finalize_plain_prot () {
	PlainCircExec * cast_circ_exec = static_cast<PlainCircExec *> (CircuitExecution::unsetCircExec());
	PlainProt * cast_prot_exec = static_cast<PlainProt*> (ProtocolExecution::unsetProtExec());

	int64_t z_index = cast_circ_exec->gid++;
	cast_circ_exec->fout << 2 << " " << 1 << " " << 0 << " " << 0 << " " << z_index << " XOR" << std::endl;

	for (auto v : cast_prot_exec->output_vec) {
		cast_circ_exec->fout << 2 << " " << 1 << " " << z_index << " " << v << " " << cast_circ_exec->gid++ << " XOR" << std::endl;
	}

	cast_circ_exec->gates += (1+cast_prot_exec->output_vec.size());
	cast_circ_exec->finalize();
	cast_prot_exec->finalize();

	delete cast_circ_exec;
	delete cast_prot_exec;
}
