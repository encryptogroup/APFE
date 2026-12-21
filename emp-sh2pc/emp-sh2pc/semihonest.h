#ifndef EMP_SEMIHONEST_H__
#define EMP_SEMIHONEST_H__

#include "emp-sh2pc/sh_gen.h"
#include "emp-sh2pc/sh_eva.h"

#include "emp-sh2pc/bl_sh_gen.h"
#include "emp-sh2pc/bl_sh_eva.h"

namespace emp {

inline SemiHonestParty* setup_semi_honest(IOChannel* io, int party, int batch_size = 1024*16) {
	if(party == ALICE) {
		HalfGateGen* t = new HalfGateGen(io);
		CircuitExecution::setCircExec(t);
		ProtocolExecution::setProtExec(new SemiHonestGen(io, t));
	} else {
		HalfGateEva* t = new HalfGateEva(io);
		CircuitExecution::setCircExec(t);
		ProtocolExecution::setProtExec(new SemiHonestEva(io, t));
	}
	return (SemiHonestParty*)ProtocolExecution::getProtExec();
}

// BASELINE
inline SemiHonestParty* setup_bl_semi_honest(IOChannel* io, int party, int batch_size = 1024*16) {
	if(party == ALICE) {
		HalfGateGen* t = new HalfGateGen(io);
		CircuitExecution::setCircExec(t);
		ProtocolExecution::setProtExec(new BaselineSemiHonestGen(io, t));
	} else {
		HalfGateEva* t = new HalfGateEva(io);
		CircuitExecution::setCircExec(t);
		ProtocolExecution::setProtExec(new BaselineSemiHonestEva(io, t));
	}
	return (SemiHonestParty*)ProtocolExecution::getProtExec();
}

inline void finalize_semi_honest() {
	delete CircuitExecution::unsetCircExec();
	delete ProtocolExecution::unsetProtExec();
}

}
#endif
