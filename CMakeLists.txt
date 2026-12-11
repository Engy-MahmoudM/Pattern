cmake_minimum_required(VERSION 3.16)
project(Savr CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
else()
  add_compile_options(/W4)
endif()

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS core/*.cpp)
list(FILTER CORE_SOURCES EXCLUDE REGEX "core/apps/")
add_library(savr_core STATIC ${CORE_SOURCES})
target_include_directories(savr_core PUBLIC core)

add_executable(server core/apps/server_main.cpp)
target_link_libraries(server savr_core)

add_executable(demo core/apps/demo_main.cpp)
target_link_libraries(demo savr_core)

enable_testing()
set(TEST_NAMES models factory state chain observer strategy facade protocol urgency decorator command adapter)
foreach(name ${TEST_NAMES})
  add_executable(test_${name} tests/test_${name}.cpp)
  target_link_libraries(test_${name} savr_core)
  add_test(NAME ${name} COMMAND test_${name})
endforeach()

add_executable(messy_version baseline_before/messy_version.cpp)
