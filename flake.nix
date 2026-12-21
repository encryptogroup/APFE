{
  description = "APFE: authenticated private function evaluation based on the emp-toolkit";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
  };

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" "x86_64-darwin" "aarch64-darwin" ];
      forAllSystems = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
    in
    {
      # package: `nix build`
      #   lib/                        emp-tool, emp-ot, emp-sh2pc, emp-ag2pc
      #   include/                    headers
      #   share/emp-tool/circuits/    circuit and LowMC data files (compiled into the binaries as EMP_CIRCUIT_PATH)
      #   libexec/<project>/test_*    test and benchmark programs
      #   bin/<project>-<name>        symlinks to libexec/<project>/test_<name>
      packages = forAllSystems (pkgs: {
        default = pkgs.stdenv.mkDerivation {
          pname = "APFE";
          version = self.shortRev or self.dirtyShortRev or "unknown";

          # only the files used by the build: changes to docs, scripts, etc. do not cause a rebuild
          src = pkgs.lib.fileset.toSource {
            root = ./.;
            fileset = pkgs.lib.fileset.unions ([
              ./CMakeLists.txt
              ./emp-tool/cmake
            ] ++ builtins.concatMap (project: [
              ./${project}/CMakeLists.txt
              ./${project}/${project} # sources (emp-tool: incl. the circuit and LowMC data files)
              ./${project}/test
            ]) [ "emp-tool" "emp-ot" "emp-sh2pc" "emp-ag2pc" ]);
          };

          nativeBuildInputs = with pkgs; [
            cmake
            xxd # converts the bristol circuit files to C++ sources (CRYPTO_IN_CIRCUIT)
          ];
          buildInputs = with pkgs; [ openssl ];

          # cnn.spfe is stored in git in several parts
          postPatch = ''
            (cd emp-tool/emp-tool/circuits/files/fluent_format && bash cnn-spfe-concat.sh)
          '';

          cmakeFlags = [
            (pkgs.lib.cmakeBool "CRYPTO_IN_CIRCUIT" true)
            (pkgs.lib.cmakeFeature "EMP_CIRCUIT_PATH" "${placeholder "out"}/share/emp-tool/circuits/files")
          ];

          # the emp libraries are compiled with -march=native (emp-tool/cmake/emp-base.cmake) and rely on
          # the CPU intrinsics enabled by it; the nix compiler wrapper strips -march=native by default
          env.NIX_ENFORCE_NO_NATIVE = "0";
          # -march=native: the result is specific to the building machine, never take it from a binary cache
          preferLocalBuild = true;
          allowSubstitutes = false;

          # the tests are two-party programs communicating over fixed network ports
          doCheck = false;

          postInstall = ''
            mkdir -p $out/bin
            for dir in $out/libexec/*; do
              project=$(basename $dir)
              for prog in $dir/test_*; do
                name=$(basename $prog)
                ln -s $prog $out/bin/$project-''${name#test_}
              done
            done
          '';

          meta = {
            description = "Authenticated private function evaluation based on the emp-toolkit";
            mainProgram = "emp-sh2pc-benchmark";
            platforms = systems;
          };
        };
      });

      # development environment: `nix develop`, then build with `./build.py` (output in build/)
      devShells = forAllSystems (pkgs: {
        default = pkgs.mkShell {
          packages = with pkgs; [
            # build
            cmake
            gnumake
            pkg-config
            openssl
            xxd # converts the bristol circuit files to C++ sources (CRYPTO_IN_CIRCUIT)
            python3 # build.py, benchmark scripts
            # debugging / profiling (see emp-*/run)
            gdb
          ] ++ lib.optionals stdenv.hostPlatform.isLinux [
            valgrind
            perf
            iproute2 # ip netns, used by the benchmark scripts
          ];

          # the emp libraries are compiled with -march=native (emp-tool/cmake/emp-base.cmake) and rely on
          # the CPU intrinsics enabled by it; the nix compiler wrapper strips -march=native by default
          NIX_ENFORCE_NO_NATIVE = 0;
        };
      });
    };
}
