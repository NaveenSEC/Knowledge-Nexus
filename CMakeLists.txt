# Knowledge-Nexus: build every C/C++ project with one command.
#   Visual Studio:  File -> Open -> Folder (this repo)       VS Code: CMake Tools extension
#   Terminal:       cmake -S . -B build && cmake --build build --config Release
#   Raspberry Pi / Linux: the same commands (the Windows-only crypto projects are skipped)
cmake_minimum_required(VERSION 3.16)
project(KnowledgeNexus LANGUAGES C CXX)

add_subdirectory(08_ProgramC)
add_subdirectory(09_ProgramC++)
add_subdirectory(10_Coding-Rules/examples-c)
add_subdirectory(10_Coding-Rules/examples-cpp)
add_subdirectory(21_AUTOSAR-Stack/hsm-integration-examples)

if(WIN32)
  add_subdirectory(06_Cryptography/C-Programs)
  add_subdirectory(06_Cryptography/CPP-Programs)
else()
  message(STATUS "Skipping Cryptography C/C++ projects: they use Windows CNG (bcrypt.h)")
endif()

enable_testing()
add_test(NAME ProgramC   COMMAND ProgramC all   WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_test(NAME ProgramCpp COMMAND ProgramCpp all WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_test(NAME CodingRulesC   COMMAND CodingRulesC   WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_test(NAME CodingRulesCpp COMMAND CodingRulesCpp WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_test(NAME AutosarHsmExamples COMMAND AutosarHsmExamples)
if(WIN32)
  add_test(NAME CryptoC   COMMAND CryptoC)
  add_test(NAME CryptoCpp COMMAND CryptoCpp)
endif()
