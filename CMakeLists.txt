cmake_minimum_required(VERSION 3.15)

#! Check every comment after the "#!"

#! CHANGE YOUR PROJECT NAME
#  It is used as your project's main executable name.
set(PROJECT_NAME cxx_perf_lab1)
project(${PROJECT_NAME} C CXX) # project(${PROJECT_NAME} C CXX ASM)

set(CMAKE_CXX_STANDARD 20)

##########################################################
# User configurable options of the template
##########################################################
set(WARNINGS_AS_ERRORS OFF)
set(ENABLE_PVS_STUDIO OFF)

set(ENABLE_UBSan OFF)
set(ENABLE_ASAN OFF)
set(ENABLE_TSan OFF)
set(ENABLE_MSAN OFF)

#! By default -- build release version if not specified otherwise.
if (NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif ()

# Warnings as errors should be imported here -- do not move this line
include(cmake/CompilerWarnings.cmake)

##########################################################
# Lab executable: Program 1 (IO)  <-- build this ALWAYS
##########################################################

add_executable(cxx_perf_io
		src/cxx_perf_io.cpp
		src/additional_4_task.cpp
		src/perf_io.cpp
)

# If timer.h is in repo root and you include it as #include "timer.h",
# this makes sure the compiler finds it:
target_include_directories(cxx_perf_io PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(cxx_perf_conv
		src/cxx_perf_conv.cpp
		src/perf_conv.cpp
		src/perf_io.cpp
)

target_include_directories(cxx_perf_conv PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(additional_task_3
		src/additional_task_3.cpp
		src/perf_io.cpp
)

target_include_directories(additional_task_3 PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/include
)

##########################################################
# Template executable (requires Boost)  <-- build ONLY if Boost exists
##########################################################

# options_parser requires boost::program_options library
find_package(Boost 1.71.0 COMPONENTS program_options system)

if (Boost_FOUND)
	add_executable(${PROJECT_NAME}
			main.cpp
			options_parser/options_parser.cpp
			options_parser/options_parser.h
	)

	target_include_directories(${PROJECT_NAME} PRIVATE options_parser)
	target_include_directories(${PROJECT_NAME} PRIVATE ${Boost_INCLUDE_DIR})
	target_link_libraries(${PROJECT_NAME} Boost::program_options Boost::system)
else()
	message(WARNING "Boost not found -> target '${PROJECT_NAME}' will NOT be built. Only 'cxx_perf_io' is available.")
endif()

##########################################################
# Additional task 1 (Boost) <-- build ONLY if Boost exists
##########################################################

if (Boost_FOUND)
	add_executable(additional_task_1
			src/additional_task_1_main.cpp
			src/additional_task_1.cpp
			src/perf_io.cpp
	)

	target_include_directories(additional_task_1 PRIVATE
			${CMAKE_CURRENT_SOURCE_DIR}/include
			${Boost_INCLUDE_DIR}
	)
else()
	message(WARNING "Boost not found -> target 'additional_task_1' will NOT be built.")
endif()

##########################################################
# Fixed CMakeLists.txt part
##########################################################

# Install only targets that exist
INSTALL(PROGRAMS
		$<TARGET_FILE:cxx_perf_io>
		$<TARGET_FILE:cxx_perf_conv>
		$<TARGET_FILE:additional_task_3>
		DESTINATION bin)

if (Boost_FOUND)
	INSTALL(PROGRAMS
			$<TARGET_FILE:${PROJECT_NAME}>
			DESTINATION bin)
endif()

# Define ALL_TARGETS variable to use in PVS and Sanitizers
set(ALL_TARGETS cxx_perf_io cxx_perf_conv)
if (Boost_FOUND)
	list(APPEND ALL_TARGETS ${PROJECT_NAME})
endif()

# Include CMake setup
include(cmake/main-config.cmake)
