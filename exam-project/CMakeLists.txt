cmake_minimum_required(VERSION 3.16)
project(secret_message LANGUAGES CXX)

add_library(secret_message INTERFACE)
target_include_directories(secret_message INTERFACE src/arm)
target_compile_features(secret_message INTERFACE cxx_std_17)

include(CTest)
if(BUILD_TESTING)
    add_executable(scaffold_contracts tests/scaffold_contracts.cpp)
    target_link_libraries(scaffold_contracts PRIVATE secret_message)
    set_target_properties(scaffold_contracts PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME scaffold_contracts COMMAND scaffold_contracts)
endif()
