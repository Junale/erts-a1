cmake_minimum_required(VERSION 3.16)
project(secret_message LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(cppcodec
    GIT_REPOSITORY https://github.com/tplgy/cppcodec.git
    GIT_TAG 302dc28f8fd5c8bf2ea8d7212aed3be884d5d166 # v0.2
)
FetchContent_GetProperties(cppcodec)
if(NOT cppcodec_POPULATED)
    FetchContent_Populate(cppcodec)
endif()

add_library(secret_message INTERFACE)
target_include_directories(secret_message INTERFACE src/arm)
target_include_directories(secret_message SYSTEM INTERFACE "${cppcodec_SOURCE_DIR}")
target_compile_features(secret_message INTERFACE cxx_std_17)

include(CTest)
if(BUILD_TESTING)
    add_executable(scaffold_contracts tests/scaffold_contracts.cpp)
    target_link_libraries(scaffold_contracts PRIVATE secret_message)
    set_target_properties(scaffold_contracts PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME scaffold_contracts COMMAND scaffold_contracts)
endif()
