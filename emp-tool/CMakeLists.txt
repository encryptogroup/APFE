cmake_minimum_required (VERSION 3.5)
project (emptool)
set(NAME "emp-tool")

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/emp-base.cmake)

IF(${CRYPTO_IN_CIRCUIT})
ADD_CUSTOM_COMMAND(
  OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/emp-tool/circuits/files/bristol_fashion/Keccak_f.txt.cpp
  COMMAND xxd -i emp-tool/circuits/files/bristol_fashion/Keccak_f.txt emp-tool/circuits/files/bristol_fashion/Keccak_f.txt.hex
  COMMAND echo "\\#include \\\"emp-tool/circuits/sha3_256.h\\\"" > emp-tool/circuits/files/bristol_fashion/Keccak_f.txt.cpp
  COMMAND cat emp-tool/circuits/files/bristol_fashion/Keccak_f.txt.hex >> emp-tool/circuits/files/bristol_fashion/Keccak_f.txt.cpp
  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  COMMENT "Compiling Keccak circuit file to binary")

ADD_CUSTOM_COMMAND(
  OUTPUT ${CMAKE_CURRENT_SOURCE_DIR}/emp-tool/circuits/files/bristol_fashion/aes_128.txt.cpp
  COMMAND xxd -i emp-tool/circuits/files/bristol_fashion/aes_128.txt emp-tool/circuits/files/bristol_fashion/aes_128.txt.hex
  COMMAND echo "\\#include \\\"emp-tool/circuits/aes_128_ctr.h\\\"" > emp-tool/circuits/files/bristol_fashion/aes_128.txt.cpp
  COMMAND cat emp-tool/circuits/files/bristol_fashion/aes_128.txt.hex >> emp-tool/circuits/files/bristol_fashion/aes_128.txt.cpp
  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
  COMMENT "Compiling aes_128 circuit file to binary")
ENDIF(${CRYPTO_IN_CIRCUIT})

set(sources
emp-tool/circuits/bristol_fashion.cpp
emp-tool/circuits/bristol_format.cpp
emp-tool/circuits/fluent_format.cpp
emp-tool/circuits/float32_add.cpp
emp-tool/circuits/float32_cos.cpp
emp-tool/circuits/float32_div.cpp
emp-tool/circuits/float32_eq.cpp
emp-tool/circuits/float32_le.cpp
emp-tool/circuits/float32_leq.cpp
emp-tool/circuits/float32_mul.cpp
emp-tool/circuits/float32_sin.cpp
emp-tool/circuits/float32_sq.cpp
emp-tool/circuits/float32_sqrt.cpp
emp-tool/circuits/float32_sub.cpp
emp-tool/circuits/float32_exp2.cpp
emp-tool/circuits/float32_exp.cpp
emp-tool/circuits/float32_ln.cpp
emp-tool/circuits/float32_log2.cpp
emp-tool/circuits/sha3_256.cpp
emp-tool/circuits/lowmchash.cpp
emp-tool/circuits/aes_128_ctr.cpp
emp-tool/circuits/commitment_scheme.cpp
emp-tool/execution/circuit_execution.cpp
emp-tool/execution/plain_circ.cpp
emp-tool/execution/plain_prot.cpp
emp-tool/execution/print_circ.cpp
emp-tool/execution/print_prot.cpp
emp-tool/execution/protocol_execution.cpp
emp-tool/gc/halfgate_eva.cpp
emp-tool/gc/halfgate_gen.cpp
emp-tool/gc/privacy_free_eva.cpp
emp-tool/gc/privacy_free_gen.cpp
emp-tool/io/file_io_channel.cpp
emp-tool/io/highspeed_net_io_channel.cpp
emp-tool/io/io_channel.cpp
emp-tool/io/mem_io_channel.cpp
emp-tool/io/net_io_channel.cpp
)

IF(${CRYPTO_IN_CIRCUIT})
set(sources
${sources}
emp-tool/circuits/files/bristol_fashion/aes_128.txt.cpp
emp-tool/circuits/files/bristol_fashion/Keccak_f.txt.cpp
)
ENDIF(${CRYPTO_IN_CIRCUIT})



find_package(OpenSSL REQUIRED)
include_directories(${OPENSSL_INCLUDE_DIR})


add_library(${NAME} SHARED ${sources})
target_link_libraries(${NAME} PUBLIC OpenSSL::Crypto)

# directory of the data files (circuits, LowMC instantiations) used at runtime, compiled into the binaries.
# defaults to the source tree; when installing, set it to the installed location:
#   -DEMP_CIRCUIT_PATH=<prefix>/share/emp-tool/circuits/files
set(EMP_CIRCUIT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/emp-tool/circuits/files" CACHE PATH "directory of the circuit and LowMC data files")
message(STATUS "EMP_CIRCUIT_PATH: ${EMP_CIRCUIT_PATH}")

# usage requirements for projects linking against the emp-tool target (see top-level CMakeLists.txt)
target_include_directories(${NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(${NAME} PUBLIC EMP_CIRCUIT_PATH=${EMP_CIRCUIT_PATH}/) # the code expects a trailing slash

# installation
install(TARGETS ${NAME} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY emp-tool DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
	FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp"
	PATTERN "files" EXCLUDE)
install(DIRECTORY emp-tool/circuits/files/ DESTINATION ${CMAKE_INSTALL_DATADIR}/emp-tool/circuits/files
	PATTERN "*.part*" EXCLUDE # cnn.spfe is installed concatenated
	PATTERN "*.hex" EXCLUDE
	PATTERN "*.txt.cpp" EXCLUDE
	PATTERN "*.sh" EXCLUDE
	PATTERN ".gitignore" EXCLUDE)

ENABLE_TESTING()
ADD_SUBDIRECTORY(test)
