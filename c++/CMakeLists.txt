cmake_minimum_required(VERSION 3.5)

project(uma_sdk
  VERSION 0.1.0
  LANGUAGES C CXX
)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(Threads REQUIRED)

set(UMA_SDK_CMAKE_INSTALL_DIR
  "${CMAKE_INSTALL_LIBDIR}/cmake/${PROJECT_NAME}"
)

set(UMA_SDK_SOURCES
  src/base.cpp
  src/handle_pose_tracker.cpp
  src/protocol/can_parser.c
  src/async_io/async_can.cpp
  src/async_io/async_serial.cpp
  src/async_io/asyncio_utils.cpp
)

add_library(${PROJECT_NAME} STATIC ${UMA_SDK_SOURCES})
add_library(${PROJECT_NAME}::${PROJECT_NAME} ALIAS ${PROJECT_NAME})

set_target_properties(${PROJECT_NAME} PROPERTIES
  EXPORT_NAME ${PROJECT_NAME}
  POSITION_INDEPENDENT_CODE ON
)

target_compile_features(${PROJECT_NAME}
  PUBLIC cxx_std_11
)

target_compile_definitions(${PROJECT_NAME}
  PUBLIC
    ASIO_ENABLE_OLD_SERVICES
    ASIO_HAS_POSIX_STREAM_DESCRIPTOR
)

target_link_libraries(${PROJECT_NAME}
  PUBLIC Threads::Threads
)

target_include_directories(${PROJECT_NAME}
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/asio>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

include(CTest)
if(BUILD_TESTING)
  add_executable(uma_sdk_handle_pose_test tests/handle_pose_test.cpp)
  target_include_directories(uma_sdk_handle_pose_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(uma_sdk_handle_pose_test PRIVATE uma_sdk::uma_sdk)
  add_test(NAME uma_sdk_handle_pose COMMAND uma_sdk_handle_pose_test)
endif()

install(TARGETS ${PROJECT_NAME}
  EXPORT ${PROJECT_NAME}Targets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(DIRECTORY include/${PROJECT_NAME}/
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${PROJECT_NAME}
)

install(DIRECTORY asio/asio
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(FILES asio/asio.hpp
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT ${PROJECT_NAME}Targets
  FILE ${PROJECT_NAME}Targets.cmake
  NAMESPACE ${PROJECT_NAME}::
  DESTINATION ${UMA_SDK_CMAKE_INSTALL_DIR}
)

configure_package_config_file(
  cmake/${PROJECT_NAME}Config.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
  INSTALL_DESTINATION ${UMA_SDK_CMAKE_INSTALL_DIR}
)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake
  DESTINATION ${UMA_SDK_CMAKE_INSTALL_DIR}
)
