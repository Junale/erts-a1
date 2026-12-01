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

add_library(secret_message STATIC
    src/arm/ActivationQueue.cpp
    src/arm/AlgorithmMethodRequest.cpp
    src/arm/AlgorithmPipe.cpp
    src/arm/Base64DecoderFilter.cpp
    src/arm/Base64DecoderPipe.cpp
    src/arm/CommunicationHandler.cpp
    src/arm/ErrorHandler.cpp
    src/arm/HardwareAlgorithmMethodRequest.cpp
    src/arm/ResultFilter.cpp
    src/arm/Scheduler.cpp
    src/arm/SoftwareAlgorithmMethodRequest.cpp
)
target_include_directories(secret_message PUBLIC src/arm)
target_include_directories(secret_message SYSTEM PUBLIC "${cppcodec_SOURCE_DIR}")
target_compile_features(secret_message PUBLIC cxx_std_17)
target_link_libraries(secret_message PUBLIC Threads::Threads)
set_target_properties(secret_message PROPERTIES CXX_EXTENSIONS OFF)

add_executable(secret_message_demo main.cpp)
target_link_libraries(secret_message_demo PRIVATE secret_message)
set_target_properties(secret_message_demo PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    add_executable(pipeline_validation tests/pipeline_validation.cpp)
    target_link_libraries(pipeline_validation PRIVATE secret_message)
    set_target_properties(pipeline_validation PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME pipeline_validation COMMAND pipeline_validation)

    add_executable(active_object tests/active_object.cpp src/hls/hls_simple.cpp)
    target_include_directories(active_object PRIVATE src/hls)
    target_link_libraries(active_object PRIVATE secret_message)
    set_target_properties(active_object PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME active_object COMMAND active_object)
    set_tests_properties(pipeline_validation active_object PROPERTIES TIMEOUT 10)
endif()
