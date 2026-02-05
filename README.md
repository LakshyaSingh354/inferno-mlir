# Inferno v2: Polyhedral Tensor Compiler

**A specialized MLIR-based compiler for generating high-performance linear algebra kernels on bare metal.**

![Build Status](https://img.shields.io/badge/build-passing-brightgreen)
![LLVM](https://img.shields.io/badge/LLVM-19.0-blue)
![Architecture](https://img.shields.io/badge/Arch-ARM64%20%7C%20RISCV-orange)

---

## The 10x Performance Signal

Inferno v2 demonstrates how **Polyhedral Optimization** (Loop Tiling) transforms memory-bound workloads. By implementing a custom MLIR pass to optimize L1 cache residency, this compiler achieves a **10.4x speedup** over standard LLVM lowering for Matrix Multiplication ($1024 \times 1024$).

| Optimization Level | Execution Time (avg) | Speedup | Cache Behavior |
| :--- | :--- | :--- | :--- |
| **Baseline (Naive Loops)** | 1.235s | 1.0x | Thrashing (L1/L2 Misses) |
| **Inferno (Tiled 32x32)** | **0.118s** | **10.4x** ⚡ | **L1 Resident** |

> *Benchmarked on Apple M1 (ARM64). Single-threaded execution.*

![speedup graph](speedup_analysis.png)
---

## Core Architecture

Inferno v2 is a vertical slice of a production tensor compiler, designed to validate affine analysis on RISC-V and ARM architectures.

### The Pipeline
1.  **Frontend (`inferno-gen`):** Programmatically constructs high-level IR using the **MLIR Affine Dialect**.
2.  **Optimizer (`inferno-opt`):**
    * **Pass:** `inferno-tile`
    * **Logic:** Uses polyhedral analysis (`isPerfectlyNested`) to identify tilable loop nests.
    * **Transform:** Applies strip-mining to decompose iteration space into cache-friendly $32 \times 32$ blocks.
3.  **Backend:** Lowers Affine IR $\to$ SCF $\to$ LLVM IR $\to$ Machine Code (x86/ARM/RISC-V).

### Key Files
* [`src/inferno-gen.cpp`](src/inferno-gen.cpp) - Graph generation frontend.
* [`src/inferno-passes.cpp`](src/inferno-passes.cpp) - **The Tiling Logic (C++).**
* [`src/inferno-opt.cpp`](src/inferno-opt.cpp) - Custom Compiler Driver linking against LLVM Core.

---

## Build & Usage

### Prerequisites
* LLVM/MLIR Project (Built from source)
* CMake 3.20+
* Ninja Build System
* Clang++ (System compiler for final linking)

### 1. Build the Compiler
```bash
mkdir build && cd build
# Point LLVM_DIR to your local LLVM build
cmake -G Ninja .. \
    -DLLVM_DIR=$HOME/llvm-project/build/lib/cmake/llvm \
    -DMLIR_DIR=$HOME/llvm-project/build/lib/cmake/mlir

ninja
```

### 2. Run the benchmark

```bash 
./run_benchmark.sh
````

## Technical Deep Dive: Why Tiling Works

The naive matrix multiplication implementation iterates through rows of Matrix A and columns of Matrix B. For large matrices ($N=1024$), a single row ($4KB$) might fit in L1 cache, but by the time the inner loop finishes, the data has been evicted.

**Inferno's Tiling Pass** restructures the loops:

```cpp
// Before (Naive)
affine.for %i = 0 to 1024 {
  affine.for %j = 0 to 1024 {
    affine.for %k = 0 to 1024 { ... }
  }
}

// After (Inferno Tiled)
affine.for %ii = 0 to 1024 step 32 {
  affine.for %jj = 0 to 1024 step 32 {
    affine.for %kk = 0 to 1024 step 32 {
      // Small 32x32 blocks fit entirely in L1 Cache!
      affine.for %i = %ii to %ii + 32 { ... }
    }
  }
}
```

### License
MIT License. Built for educational and research purposes.