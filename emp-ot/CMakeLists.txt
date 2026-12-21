cmake_minimum_required (VERSION 3.5)
project (emp-ot)
set(NAME "emp-ot")

# dependencies are taken from the top-level build (see ../CMakeLists.txt)
if(NOT TARGET emp-tool)
	message(FATAL_ERROR "${NAME} must be built as part of the top-level project: cmake -S <repo root> -B <repo root>/build")
endif()
get_target_property(EMP_TOOL_SOURCE_DIR emp-tool SOURCE_DIR)
include(${EMP_TOOL_SOURCE_DIR}/cmake/emp-base.cmake)
set(EMP-TOOL_LIBRARIES emp-tool)

set(sources
emp-ot/ferret/ferret_cot.cpp
)

add_library(${NAME} SHARED ${sources})
target_link_libraries(${NAME} PUBLIC ${EMP-TOOL_LIBRARIES})
target_include_directories(${NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# installation
install(TARGETS ${NAME} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY emp-ot DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")

ENABLE_TESTING()
ADD_SUBDIRECTORY(test)
