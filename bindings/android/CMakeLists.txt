cmake_minimum_required(VERSION 3.22.1)
project(speechfeat_android C)

set(SPEECHFEAT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../..)

add_library(speechfeat_core STATIC
    ${SPEECHFEAT_ROOT}/src/speechfeat.c
    ${SPEECHFEAT_ROOT}/src/speechfeat_mfcc.c
    ${SPEECHFEAT_ROOT}/src/speechfeat_pitch.c
)

target_include_directories(speechfeat_core
    PUBLIC
      ${SPEECHFEAT_ROOT}/include
)
target_compile_definitions(speechfeat_core PRIVATE SPEECHFEAT_BUILD)

add_library(speechfeat_jni SHARED
    src/main/cpp/speechfeat_jni.c
)

target_include_directories(speechfeat_jni
    PRIVATE
      ${SPEECHFEAT_ROOT}/include
)

target_link_libraries(speechfeat_jni
    PRIVATE
      speechfeat_core
      m
)
