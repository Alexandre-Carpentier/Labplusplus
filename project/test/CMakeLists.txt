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

message("[*] ${PROJECT_NAME} built.")
if(TARGET labapp)
    set(voltageDir ../app/measurements/physical_types/voltage)
    add_library(measurement_test_support STATIC
        ../app/tools/cMeasurementmanager.cpp
        ../app/measurements/cMeasurement.cpp
        ../app/measurements/AcquisitionSession.cpp
        ../app/main_window/plot/cSignalTable.cpp
        ${voltageDir}/dc_supply/cSupplysim.cpp
        ${voltageDir}/dc_supply/cSupplyrssim.cpp
        ${voltageDir}/oscopes/cOscopesim.cpp
        ${voltageDir}/daq/keithley_6510/c6510sim.cpp)
    target_include_directories(measurement_test_support PUBLIC $<TARGET_PROPERTY:labapp,INCLUDE_DIRECTORIES>)
    target_compile_definitions(measurement_test_support PUBLIC $<TARGET_PROPERTY:labapp,COMPILE_DEFINITIONS>)
    get_directory_property(wxLibraries DIRECTORY ../app DEFINITION wxWidgets_LIBRARIES)
    target_link_libraries(measurement_test_support PUBLIC ${wxLibraries})

    add_executable(measurement_pool_test MeasurementPoolTest.cpp)
    target_link_libraries(measurement_pool_test PRIVATE measurement_test_support)
    add_test(NAME measurement_pool COMMAND measurement_pool_test)

    add_executable(acquisition_session_test AcquisitionSessionTest.cpp
        ${voltageDir}/daq/ni_daqmx/cNiDaq.cpp
        ${voltageDir}/daq/ni_daqmx/cNiDaqsim.cpp)
    target_link_libraries(acquisition_session_test PRIVATE measurement_test_support logging)
    add_test(NAME acquisition_session COMMAND acquisition_session_test)
endif()
