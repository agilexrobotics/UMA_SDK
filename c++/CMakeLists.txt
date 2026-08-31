cmake_minimum_required(VERSION 3.5)
project(tego_sdk)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 11)
endif()

find_package(ament_cmake REQUIRED)

set(BASE_SRC
  src/base.cpp
  src/protocol/can_parser.c
  src/async_io/async_can.cpp
  src/async_io/async_serial.cpp
  src/async_io/asyncio_utils.cpp
)

add_library(${PROJECT_NAME} STATIC ${BASE_SRC})

set_target_properties(${PROJECT_NAME} PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_compile_definitions(${PROJECT_NAME}
  PUBLIC -DASIO_ENABLE_OLD_SERVICES -DASIO_HAS_POSIX_STREAM_DESCRIPTOR
)

target_link_libraries(${PROJECT_NAME} pthread)

target_include_directories(${PROJECT_NAME}
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/asio>
    $<INSTALL_INTERFACE:include>
  PRIVATE
    src
)

install(TARGETS ${PROJECT_NAME}
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
)

install(DIRECTORY include/${PROJECT_NAME}/
  DESTINATION include/${PROJECT_NAME}
)

install(DIRECTORY asio/asio
  DESTINATION include
)
install(FILES asio/asio.hpp
  DESTINATION include
)

ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET NAMESPACE tego_sdk::)
ament_export_include_directories(include)

ament_package()
