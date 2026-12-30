#############################################################################
# Author:      Alexandre CARPENTIER
# Modified by:
# Created:     20/10/25
# Copyright:   (c) Alexandre CARPENTIER
# Licence:     LGPL-2.1-or-later
#############################################################################

#########################################################################
# go modern
cmake_minimum_required(VERSION 3.12)
set(CMAKE_CXX_STANDARD 23)

# Activez Rechargement à chaud pour les compilateurs MSVC si cela est pris en charge.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project(
test_api
VERSION 1.5.7
DESCRIPTION "Tests api - (c) Alexandre CARPENTIER - LGPL-2.1-or-later"
HOMEPAGE_URL https://github.com/Alexandre-Carpentier/Labplusplus
LANGUAGES CXX
)

message("[*] Configuring ${PROJECT_NAME}...")

# add an example executable
add_executable(test_api main.cpp)

enable_testing()
add_executable(sample_row_test SampleRowTest.cpp)
add_test(NAME sample_row COMMAND sample_row_test)

add_executable(acquisition_test AcquisitionTest.cpp ../app/cycles_controler/cCycle.cpp)
add_test(NAME acquisition COMMAND acquisition_test)

message("[*] ${PROJECT_NAME} built.")