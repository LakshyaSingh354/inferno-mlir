#!/bin/bash

# 1. Define Paths
LLVM_BUILD_DIR="/Users/lakshya/Programming/AI/Projects/inferno-llvm/llvm-project/build"
MLIR_OPT="$LLVM_BUILD_DIR/bin/mlir-opt"
MLIR_TRANSLATE="$LLVM_BUILD_DIR/bin/mlir-translate"
CLANG="$LLVM_BUILD_DIR/bin/clang++"

SDKROOT=""
if command -v xcrun >/dev/null 2>&1; then
  SDKROOT="$(xcrun --show-sdk-path 2>/dev/null || true)"
fi

SYSROOT_FLAGS=()
if [ -n "$SDKROOT" ]; then
  SYSROOT_FLAGS=(-isysroot "$SDKROOT")
  if [ -d "$SDKROOT/usr/include/c++/v1" ]; then
    SYSROOT_FLAGS+=(-isystem "$SDKROOT/usr/include/c++/v1")
  fi
fi

echo "Generating IR..."
./build/inferno-gen > build-benchmark/matmul_base.mlir
./build/inferno-gen | ./build/inferno-opt --inferno-tile="tile-size=32" > build-benchmark/matmul_tiled.mlir

# Lowering (Compiler Pipeline)
# We apply a sequence of standard passes to lower Affine -> LLVM
LOWERING_FLAGS="--lower-affine --convert-scf-to-cf --convert-cf-to-llvm --convert-arith-to-llvm --convert-index-to-llvm --convert-func-to-llvm --finalize-memref-to-llvm --reconcile-unrealized-casts"

echo "Lowering Untiled..."
$MLIR_OPT build-benchmark/matmul_base.mlir $LOWERING_FLAGS -llvm-request-c-wrappers | $MLIR_TRANSLATE --mlir-to-llvmir > build-benchmark/matmul_base.ll

echo "Lowering Tiled..."
$MLIR_OPT build-benchmark/matmul_tiled.mlir $LOWERING_FLAGS -llvm-request-c-wrappers | $MLIR_TRANSLATE --mlir-to-llvmir > build-benchmark/matmul_tiled.ll

# Compile to Machine Code with Clang (Optimization Level -O3)
echo "Compiling Binaries..."
$CLANG -O3 "${SYSROOT_FLAGS[@]}" build-benchmark/matmul_base.ll benchmark.cpp -o build-benchmark/bench_base
$CLANG -O3 "${SYSROOT_FLAGS[@]}" build-benchmark/matmul_tiled.ll benchmark.cpp -o build-benchmark/bench_tiled

# Run!
echo "--------------------------------"
echo ">>> RUNNING BASELINE (No Tiling)"
./build-benchmark/bench_base
echo "--------------------------------"
echo ">>> RUNNING INFERNO OPTIMIZED (Tiled)"
./build-benchmark/bench_tiled