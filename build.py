#!/usr/bin/python3

import subprocess
import argparse
import os
import sys

template_deps = """
if [ "$(uname)" == "Darwin" ]; then
	brew list openssl || brew install openssl
 	brew list pkg-config || brew install pkg-config
 	brew list cmake || brew install cmake
else
    if command -v apt-get >/dev/null; then
        sudo apt-get install -y software-properties-common
        sudo apt-get update
        sudo apt-get install -y cmake git build-essential libssl-dev
    elif command -v yum >/dev/null; then
        sudo yum install -y python3 gcc make git cmake gcc-c++ openssl-devel
    else
        echo "System not supported yet!"
        exit 1
    fi
fi
"""

template_build = """
cmake -S {root} -B {build} -DCRYPTO_IN_CIRCUIT=ON -DCMAKE_BUILD_TYPE={build_type}
cmake --build {build} -j {jobs}
"""

template_clean = """
rm -rf {build}
"""


root_dir = os.path.dirname(os.path.abspath(__file__))
build_dir = os.path.join(root_dir, "build") # executables are placed in build/<emp-lib>/bin


parser = argparse.ArgumentParser()
parser.add_argument("-deps", "--deps", action="store_true", help="install the dependencies (openssl, cmake, g++)")
parser.add_argument("-clean", "--clean", action="store_true", help="remove the build directory")
parser.add_argument("-debug", "--debug", action="store_true", help="build with CMAKE_BUILD_TYPE=Debug")
args = parser.parse_args()

if args.deps:
	sys.exit(subprocess.call(["bash", "-c", template_deps]))
elif args.clean:
	template = template_clean.format(build=build_dir)
	print(template)
	sys.exit(subprocess.call(["bash", "-c", template]))
else:
	print("concatenate emp-tool/emp-tool/circuits/files/fluent_format/cnn.spfe")
	ret = subprocess.call(["bash", "-c", "cd emp-tool/emp-tool/circuits/files/fluent_format && ./cnn-spfe-concat.sh"], cwd=root_dir)
	if ret != 0:
		sys.exit(ret)
	template = template_build.format(
		root=root_dir,
		build=build_dir,
		build_type="Debug" if args.debug else "Release",
		jobs=os.cpu_count() or 4
	)
	print(template)
	sys.exit(subprocess.call(["bash", "-e", "-c", template]))
