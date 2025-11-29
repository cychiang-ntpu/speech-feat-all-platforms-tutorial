cmake_minimum_required(VERSION 3.15)
project(speechfeat C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_library(speechfeat
    src/speechfeat.c
    src/speechfeat_mfcc.c
    src/speechfeat_pitch.c
)

target_include_directories(speechfeat
    PUBLIC
      $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
      $<INSTALL_INTERFACE:include>
)

target_compile_definitions(speechfeat PRIVATE SPEECHFEAT_BUILD)

include(GNUInstallDirs)
install(TARGETS speechfeat
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

add_subdirectory(examples/desktop_c)
