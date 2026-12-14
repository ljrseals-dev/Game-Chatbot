cmake_minimum_required(VERSION 3.20)
project(narrative-engine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(NARRATIVE_BUILD_TESTS "Build tests" ON)
option(NARRATIVE_BUILD_CLI "Build CLI tool" ON)

add_library(narrative
    src/role.cpp
    src/plot.cpp
    src/enemy.cpp
    src/checks.cpp
    src/canon.cpp
    src/engine.cpp
)

target_include_directories(narrative
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_options(narrative PRIVATE
    -Wall -Wextra -Wpedantic -Werror
)

if(NARRATIVE_BUILD_CLI)
    add_executable(narrative-cli src/main.cpp)
    target_link_libraries(narrative-cli PRIVATE narrative)
    target_compile_options(narrative-cli PRIVATE -Wall -Wextra -Wpedantic -Werror)

    set(NARRATIVE_IMPORTED_SOURCE "" CACHE FILEPATH
        "Generated C++ translation unit from an approved Narrative Interchange artifact")
    if(NARRATIVE_IMPORTED_SOURCE)
        if(NOT IS_ABSOLUTE "${NARRATIVE_IMPORTED_SOURCE}" OR NOT EXISTS "${NARRATIVE_IMPORTED_SOURCE}")
            message(FATAL_ERROR "NARRATIVE_IMPORTED_SOURCE must be an existing absolute file path")
        endif()
        target_sources(narrative-cli PRIVATE "${NARRATIVE_IMPORTED_SOURCE}")
        target_compile_definitions(narrative-cli PRIVATE NARRATIVE_HAS_IMPORTED_CARDS=1)
    endif()
endif()

if(NARRATIVE_BUILD_TESTS)
    enable_testing()
    add_executable(narrative_tests tests/test_checks.cpp)
    target_link_libraries(narrative_tests PRIVATE narrative)
    target_compile_options(narrative_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    add_test(NAME narrative_checks COMMAND narrative_tests)
endif()
