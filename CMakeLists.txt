#############################################################################
# Author:      Alexandre CARPENTIER
# Modified by:
# Created:     20/10/25
# Copyright:   (c) Alexandre CARPENTIER
# Licence:     LGPL-2.1-or-later
#############################################################################

############################################################
# for vcpkg after ./vcpkg.exe integrate install
set(CMAKE_TOOLCHAIN_FILE "C:/DEV/vcpkg/scripts/buildsystems/vcpkg.cmake")

#########################################################################
# go modern
cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 23)

# Activez Rechargement à chaud pour les compilateurs MSVC si cela est pris en charge.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()


project(
labplusplus
VERSION 1.5.7
DESCRIPTION "Tests and measurments software - (c) Alexandre CARPENTIER - LGPL-2.1-or-later"
HOMEPAGE_URL https://github.com/Alexandre-Carpentier/Labplusplus
)

message("[*] Configuring ${PROJECT_NAME}...")

# legacy project
add_subdirectory(project) 

add_subdirectory(ai-check-arch) 
add_subdirectory(aiCheckInstruments)
add_subdirectory(aiCheckPlot)

message("[*] ${PROJECT_NAME} built.")