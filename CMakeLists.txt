cmake_minimum_required(VERSION 3.15)
project(Matcha LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/lib")

if(NOT DEFINED CMAKE_BUILD_TYPE OR "${CMAKE_BUILD_TYPE}" STREQUAL "")
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(
  libmatcha STATIC
  "./src/lib/order-book.cpp"
  "./src/lib/memManage.cpp"
  "./src/lib/ladder.cpp"
  "./src/lib/parser.cpp"
  "./src/lib/map.cpp"
)
target_include_directories(
  libmatcha PRIVATE
  "./include/lib"
)

add_executable(
  matcha
  "./src/main.cpp"
)
target_include_directories(
  matcha PRIVATE
  "./include/lib/"
)
target_link_libraries(matcha libmatcha)

add_executable(
  bench-matcha
  "./bench/src/main.cpp"
  "./bench/src/map-file.cpp"
)
target_include_directories(
  bench-matcha PRIVATE
  "./include/lib/"
  "./bench/include/"
)
target_link_libraries(bench-matcha libmatcha)
