# Third-Party Components

This project builds on the following third-party software. All of it is licensed under the MIT License; the original copyright notices and license texts are kept in the repository as listed below.

## emp-toolkit

The directories `emp-tool/`, `emp-ot/`, `emp-sh2pc/`, and `emp-ag2pc/` contain modified copies of the libraries of the [emp-toolkit](https://github.com/emp-toolkit) by Xiao Wang, Alex J. Malozemoff, Jonathan Katz, and contributors.

| Directory    | Upstream repository                                                    | Based on upstream commit                                                                                     | License                       |
|--------------|------------------------------------------------------------------------|--------------------------------------------------------------------------------------------------------------|-------------------------------|
| `emp-tool/`  | [emp-toolkit/emp-tool](https://github.com/emp-toolkit/emp-tool)        | [`8052d95`](https://github.com/emp-toolkit/emp-tool/commit/8052d95) (2025-02-07)                             | MIT, [`emp-tool/LICENSE`](emp-tool/LICENSE)   |
| `emp-ot/`    | [emp-toolkit/emp-ot](https://github.com/emp-toolkit/emp-ot)            | [`93b7aa9`](https://github.com/emp-toolkit/emp-ot/commit/93b7aa9) (2025-08-15)                               | MIT, [`emp-ot/LICENSE`](emp-ot/LICENSE)       |
| `emp-sh2pc/` | [emp-toolkit/emp-sh2pc](https://github.com/emp-toolkit/emp-sh2pc)      | [`61589f5`](https://github.com/emp-toolkit/emp-sh2pc/commit/61589f5) (2022-01-13)                            | MIT, [`emp-sh2pc/LICENSE`](emp-sh2pc/LICENSE) |
| `emp-ag2pc/` | [emp-toolkit/emp-ag2pc](https://github.com/emp-toolkit/emp-ag2pc)      | presumably [`356cfd8`](https://github.com/emp-toolkit/emp-ag2pc/commit/356cfd8) (2025-11-13)                 | MIT, [`emp-ag2pc/LICENSE`](emp-ag2pc/LICENSE) |

The upstream commits were determined by comparing the first imported version of each directory with the upstream history (the upstream commit with the most identical files).

### Modifications

- **All libraries:** combined into a single CMake build (top-level `CMakeLists.txt`) without system-wide installation; configurable location of the data files (`EMP_CIRCUIT_PATH`); removed upstream CI configuration.
- **emp-tool:** added support for the FLUENT circuit format and universal circuits for (semi-)private function evaluation (`circuits/fluent_format.*`), commitment schemes (SCAM and hash commitments, `circuits/commitment_scheme.*`, `circuits/scam*.h`, `circuits/hash_commit.h`), LowMC including CTR mode and a LowMC-based hash (`circuits/lowmc*.h`, `circuits/lowmchash.*`), generic interfaces for CTR encryption and hash functions (`circuits/ctr_encryption.h`, `circuits/hash_function.h`), and the input hardcoding optimization in the half-gates garbling (`gc/halfgate_gen.cpp`, `gc/halfgate_eva.cpp`); additional tests.
- **emp-ot:** build system integration only.
- **emp-sh2pc:** added dual execution and authenticated 2PC/PFE protocols (`dual_execution.*`, `auth2pc.*`, `authPFE.*`), a semi-honest baseline without shared PRG (`bl_sh_*`), and benchmarks (`test/benchmark.cpp`, `benchmark.py`).
- **emp-ag2pc:** added evaluation of converted FLUENT circuits and benchmarks (`test/benchmark.cpp`, `benchmark.py`).

## FLUENT

The example circuits in `emp-tool/emp-tool/circuits/files/fluent_format/` were created with / taken from [FLUENT](https://github.com/encryptogroup/FLUENT), Copyright (c) 2024 ENCRYPTO, licensed under the MIT License (see [`LICENSE-FLUENT`](emp-tool/emp-tool/circuits/files/fluent_format/LICENSE-FLUENT)). Citation:

```bibtex
@misc{fluent,
  author = {{ENCRYPTO}},
  title = {{FLUENT: A Framework for Efficient Mixed-Protocol Semi-Private Function Evaluation}},
  howpublished = {\url{https://github.com/encryptogroup/FLUENT}},
  year = {2024}
}
```

## Citation

If you use this project, please cite our paper (see [README.md](README.md#citation)) and also the emp-toolkit:

```bibtex
@misc{emp-toolkit,
  author = {Xiao Wang and Alex J. Malozemoff and Jonathan Katz},
  title = {{EMP-toolkit: Efficient MultiParty computation toolkit}},
  howpublished = {\url{https://github.com/emp-toolkit}},
  year = {2016}
}
```
