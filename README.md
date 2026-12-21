# Authenticated Private Function Evaluation (APFE)

---

This repository implements PFE with optimizations in the semi-honest setting and authenticated PFE (with authenticated function) based on the [emp-toolkit](https://github.com/emp-toolkit). This Implementation is part of our paper "Authenticated Private Function Evaluation" (ASIACCS'27). If you use this project, please cite:

```bibtex
@inproceedings{FPS27,
  author = {Jan Filipp and Protik Paul and Thomas Schneider},
  title = {{Authenticated Private Function Evaluation}},
  booktitle = {22. {ACM} {ASIA} Conference on Computer and Communications Security (ASIACCS'27)},
  year = {2027},
  publisher = {ACM},
  doi = {10.1145/3862624.3872442}
}
```

# Build

We provide two different build procedures: via a script using cmake and a packaged version using a nix flake.

## build script

The implementation is included inside the emp-toolkit libraries. Therefore, the libraries `emp-tool`, `emp-ot`, and `emp-sh2pc` must be built. Using the [`build.py`](build.py) script, all libraries are built together in the local `build/` directory (no installation into the system required); the executables are placed in `build/<library>/bin`.

- `./build.py`: build the emp-toolkit libraries (`./build.py --debug` for a debug build)
- `./build.py --deps`: install the emp-toolkit dependencies (openssl, cmake, g++), requires root privileges
- `./build.py --clean`: remove the `build/` directory

Alternatively, build directly with CMake: `cmake -S . -B build -DCRYPTO_IN_CIRCUIT=ON && cmake --build build -j`

The circuit and LowMC data files are located via the CMake variable `EMP_CIRCUIT_PATH` (default: [`emp-tool/emp-tool/circuits/files`](emp-tool/emp-tool/circuits/files) in the source tree), which is compiled into the binaries.

## Nix Flake

- `nix develop` provides a shell with all build dependencies
- `nix build` builds the complete package

The programs are available as `result/bin/<library>-<test>`, e.g. `result/bin/emp-sh2pc-benchmark` (`nix run . -- <party> <port> <circuit>`). Note that the package is compiled with `-march=native` and is therefore specific to the building machine.

# Execution

We describe how to run the benchmark program at [`emp-sh2pc/test/benchmark.cpp`](emp-sh2pc/test/benchmark.cpp) using the binary in `build/` (i.e. `./build/emp-sh2pc/bin/test_benchmark`) as used in our benchmark scripts ([`emp-sh2pc/benchmark.py`](emp-sh2pc/benchmark.py), [`emp-ag2pc/benchmark.py`](emp-ag2pc/benchmark.py)). If you're using the nix build, replace it with `result/bin/emp-sh2pc-benchmark`.

For all two party protocols the program must be run twice, once for each party (`1: Server` and `2: Client`). This can either be done via the [`run`](emp-sh2pc/run) script:

```
./emp-sh2pc/run build/emp-sh2pc/bin/test_benchmark test_circuit.spfe
```

or by manually starting the two processes (providing party and port number as arguments):

```
./build/emp-sh2pc/bin/test_benchmark 1 12345 test_circuit.spfe
./build/emp-sh2pc/bin/test_benchmark 2 12345 test_circuit.spfe
```

Note, that this will still use the localhost for network communication. In order to run another network setting, the IP-address to be used (e.g., for some network emulation) can be set in the `main()` function of [`emp-sh2pc/test/benchmark.cpp`](emp-sh2pc/test/benchmark.cpp) (requires rebuild).

# Pointer to important Implementations

- **MPC-friendly commitment scheme *SCAM*:** [`emp-tool/emp-tool/circuits/scam.h`](emp-tool/emp-tool/circuits/scam.h) and [`scam_utils.h`](emp-tool/emp-tool/circuits/scam_utils.h) (templated over a CTR-mode cipher and a hash function; `recalc()` contains the in-circuit evaluation); see [`emp-tool/test/scam.cpp`](emp-tool/test/scam.cpp) for a minimal test case
- **Building blocks for the commitment schemes:**
  - CTR-mode encryption: `LowMCCtr` in [`emp-tool/emp-tool/circuits/lowmc_ctr.h`](emp-tool/emp-tool/circuits/lowmc_ctr.h) and `AESCtr` in `emp-tool/emp-tool/circuits/aes_128_ctr`.[[`h`](emp-tool/emp-tool/circuits/aes_128_ctr.h)/[`cpp`](emp-tool/emp-tool/circuits/aes_128_ctr.cpp)]
  - hash functions: `LowMCHash` in `emp-tool/emp-tool/circuits/lowmchash`.[[`h`](emp-tool/emp-tool/circuits/lowmchash.h)/[`cpp`](emp-tool/emp-tool/circuits/lowmchash.cpp)] and `SHA3` in `emp-tool/emp-tool/circuits/sha3_256`.[[`h`](emp-tool/emp-tool/circuits/sha3_256.h)/[`cpp`](emp-tool/emp-tool/circuits/sha3_256.cpp)]
- **Implementation of the MPC-friendly cipher *LowMC*:** [`emp-tool/emp-tool/circuits/lowmc.h`](emp-tool/emp-tool/circuits/lowmc.h) (`LowMC_local` evaluates the cipher locally outside the MPC protocol; `LowMC_circuit` evaluates the cipher inside MPC; `LowMC_bristol` evaluates the cipher inside MPC by loading and executing the bristol circuit file). [`emp-tool/emp-tool/circuits/files/lowmc_instantiations/`](emp-tool/emp-tool/circuits/files/lowmc_instantiations/) contains pre-sampled LowMC instantiations.
- ***Bristol Format Circuits* of LowMC:** [`emp-tool/emp-tool/circuits/files/bristol_format/`](emp-tool/emp-tool/circuits/files/bristol_format/)`lowmc_<keysize>-<blocksize>.txt` (the `_blockcipher.txt` and `_keyschedule.txt` versions contain only the blockcipher - without keyschedule - and only the keyschedule, respectively.)
- **Universal Circuit support:** `emp-tool/emp-tool/circuits/fluent_format`.[[`h`](emp-tool/emp-tool/circuits/fluent_format.h)/[`cpp`](emp-tool/emp-tool/circuits/fluent_format.cpp)]; example circuits can be found at [`emp-tool/emp-tool/circuits/files/fluent_format`](emp-tool/emp-tool/circuits/files/fluent_format) (`.spfe` files describe the universal circuit, `.spfe.prog` files define the programming bits)
- **Shared-PRF optimization:** [`emp-sh2pc/emp-sh2pc/sh_gen.cpp`](emp-sh2pc/emp-sh2pc/sh_gen.cpp)`:feed()` and [`emp-sh2pc/emp-sh2pc/sh_eva.cpp`](emp-sh2pc/emp-sh2pc/sh_eva.cpp)`:feed()` (our baseline, the unchanged version from the original repo, is implemented in [`emp-sh2pc/emp-sh2pc/bl_sh_gen.cpp`](emp-sh2pc/emp-sh2pc/bl_sh_gen.cpp) and [`bl_sh_eva.cpp`](emp-sh2pc/emp-sh2pc/bl_sh_eva.cpp))
- **Input Hardcoding optimization:** `and_gate(const block& label, const bool plain)` in [`emp-tool/emp-tool/gc/halfgate_eva.cpp`](emp-tool/emp-tool/gc/halfgate_eva.cpp) and [`emp-tool/emp-tool/gc/halfgate_gen.cpp`](emp-tool/emp-tool/gc/halfgate_gen.cpp)
- **Dual-Execution 2PC:** `emp-sh2pc/emp-sh2pc/dual_execution`.[[`h`](emp-sh2pc/emp-sh2pc/dual_execution.h)/[`cpp`](emp-sh2pc/emp-sh2pc/dual_execution.cpp)] ([`emp-sh2pc/test/dualexec.cpp`](emp-sh2pc/test/dualexec.cpp))
- **Authenticated 2PC:** `emp-sh2pc/emp-sh2pc/auth2pc`.[[`h`](emp-sh2pc/emp-sh2pc/auth2pc.h)/[`cpp`](emp-sh2pc/emp-sh2pc/auth2pc.cpp)] ([`emp-sh2pc/test/a2pc.cpp`](emp-sh2pc/test/a2pc.cpp))
- **Authenticated PFE:** `emp-sh2pc/emp-sh2pc/authPFE`.[[`h`](emp-sh2pc/emp-sh2pc/authPFE.h)/[`cpp`](emp-sh2pc/emp-sh2pc/authPFE.cpp)] ([`emp-sh2pc/test/aPFE.cpp`](emp-sh2pc/test/aPFE.cpp))

# Acknowledgements

This project is based on the [emp-toolkit](https://github.com/emp-toolkit) by Xiao Wang, Alex J. Malozemoff, Jonathan Katz, and contributors. The directories [`emp-tool/`](emp-tool/), [`emp-ot/`](emp-ot/), [`emp-sh2pc/`](emp-sh2pc/), and [`emp-ag2pc/`](emp-ag2pc/) contain modified copies of the corresponding emp-toolkit libraries, which are licensed under the MIT License (see the `LICENSE` file in each directory: [`emp-tool`](emp-tool/LICENSE), [`emp-ot`](emp-ot/LICENSE), [`emp-sh2pc`](emp-sh2pc/LICENSE), [`emp-ag2pc`](emp-ag2pc/LICENSE)). The example circuits were created with [FLUENT](https://github.com/encryptogroup/FLUENT) (MIT License, Copyright (c) 2024 ENCRYPTO, see [`LICENSE-FLUENT`](emp-tool/emp-tool/circuits/files/fluent_format/LICENSE-FLUENT)).

See [THIRD_PARTY.md](THIRD_PARTY.md) for the upstream versions the libraries are based on and a summary of the modifications.

If you use this project, please also cite the emp-toolkit and, when using the example circuits, FLUENT:

```bibtex
@misc{emp-toolkit,
  author = {Xiao Wang and Alex J. Malozemoff and Jonathan Katz},
  title = {{EMP-toolkit: Efficient MultiParty computation toolkit}},
  howpublished = {\url{https://github.com/emp-toolkit}},
  year = {2016}
}
```

```bibtex
@misc{fluent,
  author = {{ENCRYPTO}},
  title = {{FLUENT: A Framework for Efficient Mixed-Protocol Semi-Private Function Evaluation}},
  howpublished = {\url{https://github.com/encryptogroup/FLUENT}},
  year = {2024}
}
```

# License

The original contributions of this project are licensed under the [MIT License](LICENSE). The third-party components keep their respective licenses, see [THIRD_PARTY.md](THIRD_PARTY.md).
