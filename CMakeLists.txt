cmake_minimum_required(VERSION 3.16)
project(SecondServing CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT MSVC)
  add_compile_options(-Wall -Wextra)
else()
  # MSVC does not understand -Wall -Wextra; /W4 is its equivalent warning level.
  add_compile_options(/W4)
endif()

# Every .cpp under core/ except the programs in core/apps/ goes into one library.
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS core/*.cpp)
list(FILTER CORE_SOURCES EXCLUDE REGEX "core/apps/")
add_library(secondserving_core STATIC ${CORE_SOURCES})
target_include_directories(secondserving_core PUBLIC core)

# The program the GUI starts: reads protocol lines on stdin, answers on stdout.
add_executable(server core/apps/server_main.cpp)
target_link_libraries(server secondserving_core)

# Scripted console demo (F12). It talks to the core only through the Facade.
add_executable(demo core/apps/demo_main.cpp)
target_link_libraries(demo secondserving_core)

enable_testing()
# A test name is added here only when tests/test_<name>.cpp exists.
set(TEST_NAMES models factory state chain observer strategy facade protocol urgency decorator command adapter)
foreach(name ${TEST_NAMES})
  add_executable(test_${name} tests/test_${name}.cpp)
  target_link_libraries(test_${name} secondserving_core)
  add_test(NAME ${name} COMMAND test_${name})
endforeach()

# The deliberately messy "before" version (spec section 13). It does not use the core library.
add_executable(messy_version baseline_before/messy_version.cpp)
