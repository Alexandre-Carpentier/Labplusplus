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
project(doFunctionnalCheck)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

message("[*] Building ${PROJECT_NAME}")
find_program(CODEX_EXECUTABLE NAMES codex codex.exe)
if(NOT CODEX_EXECUTABLE)
    set(CODEX_EXECUTABLE "codex")
endif()

add_executable(doFunctionnalCheck main.cpp)
target_compile_definitions(doFunctionnalCheck PRIVATE
    CODEX_PATH="${CODEX_EXECUTABLE}"
    REVIEW_DIRECTORY="${CMAKE_CURRENT_SOURCE_DIR}"
)

add_custom_target(ai-check-functionnality
    COMMAND doFunctionnalCheck --new-console
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Running Codex functionnal review"
    USES_TERMINAL
    VERBATIM
)
