cmake_minimum_required(VERSION 3.5)
project(Poisson_solver CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# -----------------------------------------------------------------------------
#  Поиск установленной библиотеки INMOST.
#  Путь к установке можно задать через -DINMOST_DIR=<path to install prefix>.
#  По умолчанию используется локальная сборка рядом с исходниками задания.
# -----------------------------------------------------------------------------
if(NOT INMOST_DIR)
    set(INMOST_DIR "$ENV{INMOST_DIR}")
endif()

find_package(inmost REQUIRED PATHS "${INMOST_DIR}" "${INMOST_DIR}/lib/cmake" NO_DEFAULT_PATH)

include_directories(${INMOST_INCLUDE_DIRS})
add_definitions(${INMOST_DEFINITIONS})
link_directories(${INMOST_LIBRARY_DIRS})

add_executable(Poisson_solver Poisson_solver.cpp)
target_link_libraries(Poisson_solver ${INMOST_LIBRARIES})

# На Windows/MinGW статически линкуем libstdc++/libgcc, чтобы исполняемый файл
# не зависел от того, какая версия libstdc++-6.dll окажется первой в PATH
# (например, от поставляемой вместе с Git for Windows и несовместимой по ABI).
if(MINGW)
    target_link_options(Poisson_solver PRIVATE -static-libstdc++ -static-libgcc -static)
endif()
