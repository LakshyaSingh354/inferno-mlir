#include <iostream>
#include <vector>
#include <chrono>
#include <random>

extern "C" void matmul(float* A, float* A_aligned, long offset_A, long size_A_0, long size_A_1, long stride_A_0, long stride_A_1,
    float* B, float* B_aligned, long offset_B, long size_B_0, long size_B_1, long stride_B_0, long stride_B_1,
    float* C, float* C_aligned, long offset_C, long size_C_0, long size_C_1, long stride_C_0, long stride_C_1);

int main() {
    const int N = 1024;
    std::vector<float> A(N * N, 1.0f);
    std::vector<float> B(N * N, 2.0f);
    std::vector<float> C(N * N, 0.0f);

    // Warmup run
    std::cout << "Running Warmup...\n";
    matmul(A.data(), A.data(), 0, N, N, N, 1,
           B.data(), B.data(), 0, N, N, N, 1,
           C.data(), C.data(), 0, N, N, N, 1);

    // Timed run
    std::cout << "Running Benchmark...\n";
    auto start = std::chrono::high_resolution_clock::now();
    
    for(int i=0; i<10; i++) {
        matmul(A.data(), A.data(), 0, N, N, N, 1,
               B.data(), B.data(), 0, N, N, N, 1,
               C.data(), C.data(), 0, N, N, N, 1);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;
    
    std::cout << "Total time (10 runs): " << diff.count() << " s\n";
    std::cout << "Average time: " << diff.count() / 1.0 << " s\n";
    
    // validation
    std::cout << "C[0] = " << C[0] << "\n";
    
    return 0;
}