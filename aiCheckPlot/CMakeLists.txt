############################################################
# Author:      Alexandre CARPENTIER
# Modified by:
# Created:     2026/09/10
# Copyright:   (c) Alexandre CARPENTIER
# Licence:     LGPL-2.1-or-later
############################################################

############################################################
# go modern cpp
set(CMAKE_CXX_STANDARD 23)

############################################################
# Launch the architecture review
project(aiCheckPlot)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

message("[*] Building ${PROJECT_NAME}")
find_program(CODEX_EXECUTABLE NAMES codex codex.exe)
if(NOT CODEX_EXECUTABLE)
    set(CODEX_EXECUTABLE "codex")
endif()

add_executable(aiCheckPlot main.cpp)
if(WIN32)
    target_link_libraries(aiCheckPlot PRIVATE shell32)
endif()

target_compile_definitions(aiCheckPlot PRIVATE
    CODEX_PATH="${CODEX_EXECUTABLE}"
    REVIEW_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}"
)
