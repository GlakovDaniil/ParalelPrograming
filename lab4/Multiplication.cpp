#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>
#include <cuda_runtime.h>

using namespace std;

// CUDA-ядро: каждый поток вычисляет один элемент C[row][col]
__global__ void matrixMulKernel(const double* A, const double* B, double* C, int N) {
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;

    if (row < N && col < N) {
        double sum = 0.0;
        for (int k = 0; k < N; ++k) {
            sum += A[row * N + k] * B[k * N + col];
        }
        C[row * N + col] = sum;
    }
}

int main() {
    int N;
    ifstream in("input.txt");
    if (!in.is_open()) {
        cerr << "Ошибка открытия input.txt\n";
        return 1;
    }
    in >> N; // размерность матриц

    size_t bytes = static_cast<size_t>(N) * N * sizeof(double);

    // Храним матрицы в плоском виде (1D массив) для копирования на GPU
    vector<double> h_A(N * N);
    vector<double> h_B(N * N);
    vector<double> h_C(N * N, 0.0);

    // Чтение матрицы A
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            in >> h_A[i * N + j];

    // Чтение матрицы B
    for (int i = 0; i < N; ++i)
        for (int j = 0; j < N; ++j)
            in >> h_B[i * N + j];
    in.close();

    // Выделение памяти на видеокарте
    double* d_A, * d_B, * d_C;
    cudaError_t allocErr = cudaMalloc(&d_A, bytes);
    if (allocErr != cudaSuccess) {
        cout << "Malloc error: " << cudaGetErrorString(allocErr) << "\n";
        return 1;
    }
    cudaMalloc(&d_B, bytes);
    cudaMalloc(&d_C, bytes);

    // Копирование данных с CPU на GPU
    cudaMemcpy(d_A, h_A.data(), bytes, cudaMemcpyHostToDevice);
    cudaMemcpy(d_B, h_B.data(), bytes, cudaMemcpyHostToDevice);

    // Настройка сетки потоков (блоки 16x16 = 256 потоков на блок)
    int BLOCK_X = 32;
    int BLOCK_Y = 8;
    dim3 threadsPerBlock(BLOCK_X, BLOCK_Y);
    dim3 blocksPerGrid((N + BLOCK_X - 1) / BLOCK_X,
        (N + BLOCK_Y - 1) / BLOCK_Y);


    // Создание событий CUDA для замера времени на GPU
    cudaEvent_t start, stop;
    cudaEventCreate(&start);
    cudaEventCreate(&stop);

    // Запуск таймера и вычислений
    cudaEventRecord(start);
    matrixMulKernel << <blocksPerGrid, threadsPerBlock >> > (d_A, d_B, d_C, N);
    matrixMulKernel << <blocksPerGrid, threadsPerBlock >> > (d_A, d_B, d_C, N);

    cudaError_t err = cudaGetLastError();
    if (err != cudaSuccess) {
        cerr << "Ошибка запуска ядра CUDA: " << cudaGetErrorString(err) << "\n";
        return 1;
    }

    cudaEventRecord(stop);

    // Ожидание завершения работы GPU
    cudaEventSynchronize(stop);

    float milliseconds = 0.0f;
    cudaEventElapsedTime(&milliseconds, start, stop);

    // Копирование результата обратно с GPU на CPU
    cudaMemcpy(h_C.data(), d_C, bytes, cudaMemcpyDeviceToHost);

    // Освобождение ресурсов
    cudaEventDestroy(start);
    cudaEventDestroy(stop);
    cudaFree(d_A);
    cudaFree(d_B);
    cudaFree(d_C);

    // Запись результатов
    ofstream out("matrix_results.txt");
    out << "Объем задачи (N): " << N << "x" << N << "\n";

    out << fixed << setprecision(4);
    out << "Время выполнения: " << milliseconds << " мс\n";
    out << "--- Результирующая матрица ---\n";

    out << fixed << setprecision(2);
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            out << h_C[i * N + j] << " ";
        }
        out << "\n";
    }
    out.close();

    return 0;
}
