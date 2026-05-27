cmake_minimum_required(VERSION 3.5)
project(task4 CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(NOT INMOST_DIR)
    set(INMOST_DIR "$ENV{INMOST_DIR}")
endif()

find_package(inmost REQUIRED PATHS "${INMOST_DIR}" "${INMOST_DIR}/lib/cmake" NO_DEFAULT_PATH)

include_directories(${INMOST_INCLUDE_DIRS})
add_definitions(${INMOST_DEFINITIONS})
link_directories(${INMOST_LIBRARY_DIRS})

add_executable(task4 main.cpp)
target_link_libraries(task4 ${INMOST_LIBRARIES})


if(MINGW)
    target_link_options(task4 PRIVATE -static-libstdc++ -static-libgcc -static)
endif()
