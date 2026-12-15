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

set(ERTS_FREERTOS_INCLUDE_DIRS "" CACHE STRING
    "FreeRTOS and BSP include directories for the target application")
set(ERTS_FREERTOS_LIBRARIES "" CACHE STRING
    "FreeRTOS and BSP libraries for the target application")

add_library(secret_message STATIC
    src/arm/active_object/ActivationQueue.cpp
    src/arm/active_object/AlgorithmMethodRequest.cpp
    src/arm/active_object/Scheduler.cpp
    src/arm/algorithm/AlgorithmPipe.cpp
    src/arm/algorithm/HardwareAlgorithmMethodRequest.cpp
    src/arm/algorithm/SoftwareAlgorithmMethodRequest.cpp
    src/arm/communication/CommunicationHandler.cpp
    src/arm/communication/ErrorHandler.cpp
    src/arm/decoder/Base64DecoderFilter.cpp
    src/arm/decoder/Base64DecoderPipe.cpp
    src/arm/result/ResultFilter.cpp
    src/arm/result/ResultPipe.cpp
    src/hls/hls_simple.cpp
)
target_include_directories(secret_message SYSTEM PUBLIC "${cppcodec_SOURCE_DIR}")
if(ERTS_FREERTOS_INCLUDE_DIRS)
    target_include_directories(secret_message PUBLIC ${ERTS_FREERTOS_INCLUDE_DIRS})
endif()
target_compile_features(secret_message PUBLIC cxx_std_11)
if(ERTS_FREERTOS_LIBRARIES)
    target_link_libraries(secret_message PUBLIC ${ERTS_FREERTOS_LIBRARIES})
endif()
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

    add_executable(active_object tests/active_object.cpp)
    target_link_libraries(active_object PRIVATE secret_message)
    set_target_properties(active_object PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME active_object COMMAND active_object)
    set_tests_properties(pipeline_validation active_object PROPERTIES TIMEOUT 10)
endif()
