cmake_minimum_required(VERSION 3.16)
project(SemanticLint LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# ------------------------------------------------------------------
# Surelog / UHDM
#
# Ожидается установка через:
#   cmake -DSURELOG_DIR=/usr/local ..
# или переменная окружения SURELOG_DIR.
# ------------------------------------------------------------------
if(DEFINED ENV{SURELOG_DIR})
set(SURELOG_DIR "$ENV{SURELOG_DIR}")
elseif(NOT SURELOG_DIR)
set(SURELOG_DIR "/usr/local")
endif()
message(STATUS "SURELOG_DIR = ${SURELOG_DIR}")
find_library(LIB_SURELOG NAMES surelog
HINTS "${SURELOG_DIR}/lib" REQUIRED)
find_library(LIB_UHDM    NAMES uhdm
HINTS "${SURELOG_DIR}/lib" REQUIRED)
find_library(LIB_CAPNP   NAMES capnp
HINTS "${SURELOG_DIR}/lib" REQUIRED)
find_library(LIB_KJ      NAMES kj
HINTS "${SURELOG_DIR}/lib" REQUIRED)
find_library(LIB_ANTLR4  NAMES antlr4-runtime
HINTS "${SURELOG_DIR}/lib" REQUIRED)
# ------------------------------------------------------------------
# Исходники правил
#
# Добавить новое правило: одна строка здесь.
# ------------------------------------------------------------------
set(RULE_SOURCES
linter/src/UHDM_WALKER.cpp
linter/src/assignment_patterns_values.cpp
linter/src/incomplete_assignment_pattern.cpp
)
# ------------------------------------------------------------------
# Бинарник
# ------------------------------------------------------------------
add_executable(verihogg
linter/src/main.cpp
${RULE_SOURCES}
)
target_include_directories(verihogg PRIVATE
linter/include
${SURELOG_DIR}/include
${SURELOG_DIR}/include/uhdm
)
target_link_libraries(verihogg PRIVATE
${LIB_SURELOG}
${LIB_UHDM}
${LIB_ANTLR4}
${LIB_CAPNP}
${LIB_KJ}
z
dl pthread
)
# ------------------------------------------------------------------
# Установка
# ------------------------------------------------------------------
install(TARGETS verihogg DESTINATION bin)
