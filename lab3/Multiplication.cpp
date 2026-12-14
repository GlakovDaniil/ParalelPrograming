#include <mpi.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>

using namespace std;

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int N = 0;
    vector<double> A;
    vector<double> B;
    vector<double> C;

    if (rank == 0) {
        ifstream in("input.txt");
        if (!in.is_open()) {
            cerr << "Ошибка: не найден файл input.txt\n";
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        in >> N;

        A.resize(N * N);
        B.resize(N * N);
        C.resize(N * N, 0.0);

        for (int i = 0; i < N * N; ++i) in >> A[i];
        for (int i = 0; i < N * N; ++i) in >> B[i];
        in.close();
    }

    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (rank != 0) {
        B.resize(N * N);
    }

    vector<int> sendcounts(size);
    vector<int> displs(size);
    int base_rows = N / size;
    int rem = N % size;
    int offset = 0;

    for (int i = 0; i < size; ++i) {
        int rows = base_rows + (i < rem ? 1 : 0);
        sendcounts[i] = rows * N;
        displs[i] = offset * N;
        offset += rows;
    }

    int local_rows = sendcounts[rank] / N;
    vector<double> local_A(local_rows * N);
    vector<double> local_C(local_rows * N, 0.0);

    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();

    MPI_Bcast(B.data(), N * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Scatterv(A.data(), sendcounts.data(), displs.data(), MPI_DOUBLE,
        local_A.data(), local_rows * N, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    for (int i = 0; i < local_rows; ++i) {
        for (int j = 0; j < N; ++j) {
            double sum = 0.0;
            for (int k = 0; k < N; ++k) {
                sum += local_A[i * N + k] * B[k * N + j];
            }
            local_C[i * N + j] = sum;
        }
    }

    MPI_Gatherv(local_C.data(), local_rows * N, MPI_DOUBLE,
        C.data(), sendcounts.data(), displs.data(), MPI_DOUBLE, 0, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);
    double end = MPI_Wtime();
    double duration_ms = (end - start) * 1000.0;

    if (rank == 0) {
        ofstream out("matrix_results.txt");
        out << "Объем задачи (N): " << N << "x" << N << "\n";
        out << fixed << setprecision(4);
        out << "Время выполнения: " << duration_ms << " мс\n";
        out << "--- Результирующая матрица ---\n";

        out << fixed << setprecision(2);
        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < N; ++j) {
                out << C[i * N + j] << " ";
            }
            out << "\n";
        }
        out.close();
    }

    MPI_Finalize();
    return 0;
}
