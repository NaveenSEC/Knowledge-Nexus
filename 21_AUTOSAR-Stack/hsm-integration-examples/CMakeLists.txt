# AUTOSAR HSM-integration examples. No external libraries.
#   cmake -S . -B build && cmake --build build --config Release && ctest --test-dir build -C Release
cmake_minimum_required(VERSION 3.16)
project(AutosarHsmExamples LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(COMMON_SRC Aes128Cmac.c HostRng.c Csm_HostStub.c FvM.c MiniSecOC.c)
add_executable(AutosarHsmExamples ${COMMON_SRC} Dcm_SecurityCallouts.c SecureBootGate.c test_main.c)
if(WIN32)
  target_compile_definitions(AutosarHsmExamples PRIVATE WIN32_LEAN_AND_MEAN)
  target_link_libraries(AutosarHsmExamples PRIVATE bcrypt)
endif()
if(MSVC)
  target_compile_options(AutosarHsmExamples PRIVATE /W4 /sdl /utf-8)
else()
  target_compile_options(AutosarHsmExamples PRIVATE -Wall -Wextra -Wconversion)
endif()

# Two-board SecOC node: Linux only (SocketCAN + UDP) -> Raspberry Pi, Dragon Q6A, WSL, VM
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_executable(secoc_node ${COMMON_SRC} secoc_node.c)
  target_compile_definitions(secoc_node PRIVATE SECOC_AUTH_PDU_LEN=3u)
  target_compile_options(secoc_node PRIVATE -Wall -Wextra -Wconversion)
endif()

enable_testing()
add_test(NAME AutosarHsmExamples COMMAND AutosarHsmExamples)
