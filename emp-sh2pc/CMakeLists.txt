cmake_minimum_required (VERSION 3.5)
project (emp-sh2pc)
set(NAME "emp-sh2pc")

# dependencies are taken from the top-level build (see ../CMakeLists.txt)
if(NOT TARGET emp-ot)
	message(FATAL_ERROR "${NAME} must be built as part of the top-level project: cmake -S <repo root> -B <repo root>/build")
endif()
get_target_property(EMP_TOOL_SOURCE_DIR emp-tool SOURCE_DIR)
include(${EMP_TOOL_SOURCE_DIR}/cmake/emp-base.cmake)
set(EMP-OT_LIBRARIES emp-ot)

set(sources
emp-sh2pc/dual_execution.cpp
emp-sh2pc/auth2pc.cpp
emp-sh2pc/authPFE.cpp
emp-sh2pc/sh_eva.cpp
emp-sh2pc/sh_gen.cpp
emp-sh2pc/sh_party.cpp
emp-sh2pc/bl_sh_eva.cpp
emp-sh2pc/bl_sh_gen.cpp
)

add_library(${NAME} SHARED ${sources})
target_link_libraries(${NAME} PUBLIC ${EMP-OT_LIBRARIES})

# installation
install(TARGETS ${NAME} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY emp-sh2pc DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

ENABLE_TESTING()
ADD_SUBDIRECTORY(test)
