#!/bin/bash
set -euo pipefail

# 1. Define Paths
LLVM_BUILD_DIR="${LLVM_BUILD_DIR:-your/path/to/llvm-project/build}"
MLIR_OPT="$LLVM_BUILD_DIR/bin/mlir-opt"
MLIR_TRANSLATE="$LLVM_BUILD_DIR/bin/mlir-translate"
CLANG="$LLVM_BUILD_DIR/bin/clang++"

TARGET="riscv64-unknown-linux-gnu"
RISCV_GCC="${RISCV_GCC:-riscv64-unknown-linux-gnu-g++}"
if ! command -v "$RISCV_GCC" >/dev/null 2>&1 && command -v riscv64-linux-gnu-g++ >/dev/null 2>&1; then
  RISCV_GCC="riscv64-linux-gnu-g++"
fi

RISCV_SYSROOT="${RISCV_SYSROOT:-}"
if [ -z "$RISCV_SYSROOT" ] && command -v "$RISCV_GCC" >/dev/null 2>&1; then
  RISCV_SYSROOT="$("$RISCV_GCC" --print-sysroot)"
fi

if [ -z "$RISCV_SYSROOT" ] || [ ! -d "$RISCV_SYSROOT" ]; then
  echo "RISCV_SYSROOT is not set or invalid."
  echo "Set RISCV_SYSROOT to a riscv64 Linux sysroot (glibc/musl)."
  echo "Example: export RISCV_SYSROOT=/path/to/riscv64-linux-gnu/sysroot"
  exit 1
fi

QEMU_BIN="${QEMU_BIN:-qemu-riscv64}"
if ! command -v "$QEMU_BIN" >/dev/null 2>&1; then
  echo "qemu-riscv64 not found. Install with: brew install qemu"
  exit 1
fi

GCC_TOOLCHAIN_FLAGS=()
if command -v "$RISCV_GCC" >/dev/null 2>&1; then
  GCC_TOOLCHAIN_ROOT="$(dirname "$(dirname "$(command -v "$RISCV_GCC")")")"
  GCC_TOOLCHAIN_FLAGS=(--gcc-toolchain "$GCC_TOOLCHAIN_ROOT")
fi

echo "Generating IR..."
./build/inferno-gen > build-benchmark/matmul_base.mlir
./build/inferno-gen | ./build/inferno-opt --inferno-tile="tile-size=32" > build-benchmark/matmul_tiled.mlir

# Lowering (Compiler Pipeline)
LOWERING_FLAGS="--lower-affine --convert-scf-to-cf --convert-cf-to-llvm --convert-arith-to-llvm --convert-index-to-llvm --convert-func-to-llvm --finalize-memref-to-llvm --reconcile-unrealized-casts"

echo "Lowering Untiled..."
$MLIR_OPT build-benchmark/matmul_base.mlir $LOWERING_FLAGS -llvm-request-c-wrappers | $MLIR_TRANSLATE --mlir-to-llvmir > build-benchmark/matmul_base.ll

echo "Lowering Tiled..."
$MLIR_OPT build-benchmark/matmul_tiled.mlir $LOWERING_FLAGS -llvm-request-c-wrappers | $MLIR_TRANSLATE --mlir-to-llvmir > build-benchmark/matmul_tiled.ll

# Compile to RISC-V Linux Binaries
echo "Compiling RISC-V Binaries..."
CXXFLAGS=(--target="$TARGET" --sysroot "$RISCV_SYSROOT" -O3 -stdlib=libstdc++)
$CLANG "${CXXFLAGS[@]}" "${GCC_TOOLCHAIN_FLAGS[@]}" build-benchmark/matmul_base.ll benchmark.cpp -o bench_base.riscv
$CLANG "${CXXFLAGS[@]}" "${GCC_TOOLCHAIN_FLAGS[@]}" build-benchmark/matmul_tiled.ll benchmark.cpp -o bench_tiled.riscv

# Run with QEMU user-mode (use sysroot for dynamic linker + libs)
echo "--------------------------------"
echo ">>> RUNNING BASELINE (No Tiling)"
"$QEMU_BIN" -L "$RISCV_SYSROOT" ./build-benchmark/bench_base.riscv
echo "--------------------------------"
echo ">>> RUNNING INFERNO OPTIMIZED (Tiled)"
"$QEMU_BIN" -L "$RISCV_SYSROOT" ./build-benchmark/bench_tiled.riscv
