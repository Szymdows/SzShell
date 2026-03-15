cmake_minimum_required(VERSION 3.20)
project(SzShell VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Platform detection ─────────────────────────────────────────────────────────
if(WIN32)
    add_compile_definitions(SZSHELL_WINDOWS)
    message(STATUS "SzShell: Building for Windows")
elseif(APPLE)
    add_compile_definitions(SZSHELL_MACOS)
    message(STATUS "SzShell: Building for macOS")
else()
    add_compile_definitions(SZSHELL_LINUX)
    message(STATUS "SzShell: Building for Linux")
endif()

# ── Sources ────────────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/shell.cpp
    src/lexer.cpp
    src/parser.cpp
    src/executor.cpp
    src/builtins.cpp
    src/platform.cpp
    src/environment.cpp
    src/history.cpp
)

set(HEADERS
    include/shell.h
    include/lexer.h
    include/parser.h
    include/executor.h
    include/builtins.h
    include/platform.h
    include/environment.h
    include/history.h
    include/common.h
)

include_directories(include)

add_executable(szshell ${SOURCES} ${HEADERS})

# ── Windows: link against needed libs ─────────────────────────────────────────
if(WIN32)
    target_link_libraries(szshell PRIVATE kernel32)
endif()

# ── Compiler warnings ─────────────────────────────────────────────────────────
if(MSVC)
    target_compile_options(szshell PRIVATE /W4)
else()
    target_compile_options(szshell PRIVATE -Wall -Wextra -Wpedantic)
endif()

message(STATUS "SzShell v${PROJECT_VERSION} configured successfully.")
