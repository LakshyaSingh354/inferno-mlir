cmake_minimum_required(VERSION 3.20)
project(inferno-v2)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(LLVM_DIR "/Users/lakshya/Programming/AI/Projects/inferno-llvm/llvm-project/build/lib/cmake/llvm")
set(MLIR_DIR "/Users/lakshya/Programming/AI/Projects/inferno-llvm/llvm-project/build/lib/cmake/mlir")

find_package(LLVM REQUIRED CONFIG)
find_package(MLIR REQUIRED CONFIG)

list(APPEND CMAKE_MODULE_PATH "${LLVM_CMAKE_DIR}")
list(APPEND CMAKE_MODULE_PATH "${MLIR_CMAKE_DIR}")

include(TableGen)
include(AddLLVM)
include(AddMLIR)

include_directories(${LLVM_INCLUDE_DIRS})
include_directories(${MLIR_INCLUDE_DIRS})
link_directories(${LLVM_BUILD_LIBRARY_DIR})
add_definitions(${LLVM_DEFINITIONS})

add_executable(inferno-opt
  src/inferno-opt.cpp
  src/inferno-passes.cpp
)
add_executable(inferno-gen src/inferno-gen.cpp)

llvm_update_compile_flags(inferno-opt)
llvm_update_compile_flags(inferno-gen)

target_link_libraries(inferno-opt PRIVATE
  MLIRMlirOptMain
  MLIRArithDialect
)

target_link_libraries(inferno-gen PRIVATE
  MLIRIR
  MLIRSupport
  MLIRAffineDialect
  MLIRFuncDialect
  MLIRMemRefDialect
  MLIRArithDialect
  LLVMSupport
)