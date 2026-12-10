cmake_minimum_required(VERSION 3.16)
project(SecondServing CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /EHsc)
else()
    add_compile_options(-Wall -Wextra)
endif()

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS core/*.cpp)
list(FILTER CORE_SOURCES EXCLUDE REGEX "core/apps/")

add_library(secondserving_core STATIC ${CORE_SOURCES})
target_include_directories(secondserving_core PUBLIC core)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/core/apps/server_main.cpp")
    add_executable(server core/apps/server_main.cpp)
    target_link_libraries(server secondserving_core)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/core/apps/demo_main.cpp")
    add_executable(demo core/apps/demo_main.cpp)
    target_link_libraries(demo secondserving_core)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/baseline_before/messy_version.cpp")
    add_executable(messy_version baseline_before/messy_version.cpp)
endif()

enable_testing()
set(TEST_NAMES models factory state chain observer strategy facade protocol features decorator command)
foreach(name ${TEST_NAMES})
    add_executable(test_${name} tests/test_${name}.cpp)
    target_link_libraries(test_${name} secondserving_core)
    add_test(NAME ${name} COMMAND test_${name})
endforeach()

