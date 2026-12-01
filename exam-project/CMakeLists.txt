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

find_package(Threads REQUIRED)

add_library(secret_message INTERFACE)
target_include_directories(secret_message INTERFACE src/arm)
target_include_directories(secret_message SYSTEM INTERFACE "${cppcodec_SOURCE_DIR}")
target_compile_features(secret_message INTERFACE cxx_std_17)
target_link_libraries(secret_message INTERFACE Threads::Threads)

add_executable(secret_message_demo main.cpp)
target_link_libraries(secret_message_demo PRIVATE secret_message)
set_target_properties(secret_message_demo PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    add_executable(scaffold_contracts tests/scaffold_contracts.cpp)
    target_link_libraries(scaffold_contracts PRIVATE secret_message)
    set_target_properties(scaffold_contracts PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME scaffold_contracts COMMAND scaffold_contracts)
    add_executable(communication_handler_smoke tests/communication_handler_smoke.cpp)
    target_link_libraries(communication_handler_smoke PRIVATE secret_message)
    set_target_properties(communication_handler_smoke PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME communication_routing
        COMMAND ${CMAKE_COMMAND} "-DEXECUTABLE=$<TARGET_FILE:communication_handler_smoke>"
                -DSCENARIO=routing -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_communication.cmake")
    add_test(NAME secret_message_demo
        COMMAND ${CMAKE_COMMAND} "-DEXECUTABLE=$<TARGET_FILE:secret_message_demo>"
                -DSCENARIO=demo -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_communication.cmake")
    set_tests_properties(communication_routing secret_message_demo PROPERTIES TIMEOUT 10)
endif()
