#include <iostream>
#include <vector>
#include <mpi.h>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int N = 12; // Tamaño total de los vectores (debe ser divisible por 'size')
    int n_local = N / size; // Cuántos elementos le tocan a cada proceso

    // Buffers locales para que cada proceso trabaje
    std::vector<double> x_local(n_local);
    std::vector<double> y_local(n_local);

    // Solo el Proceso 0 tiene los datos completos
    if (rank == 0) {
        std::vector<double> X = {1,2,3,4,5,6,7,8,9,10,11,12};
        std::vector<double> Y = {1,1,1,1,1,1,1,1,1,1,1,1};

        // Repartimos X e Y
        MPI_Scatter(X.data(), n_local, MPI_DOUBLE, x_local.data(), n_local, MPI_DOUBLE, 0, MPI_COMM_WORLD);
        MPI_Scatter(Y.data(), n_local, MPI_DOUBLE, y_local.data(), n_local, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    } else {
        // Los esclavos también llaman a Scatter pero los buffers de origen son NULL o ignorados
        MPI_Scatter(NULL, n_local, MPI_DOUBLE, x_local.data(), n_local, MPI_DOUBLE, 0, MPI_COMM_WORLD);
        MPI_Scatter(NULL, n_local, MPI_DOUBLE, y_local.data(), n_local, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    }

    // --- CÁLCULO LOCAL ---
    double suma_parcial = 0;
    for(int i = 0; i < n_local; i++) {
        suma_parcial += x_local[i] * y_local[i];
    }
    std::cout << "Proceso " << rank << " calculo suma parcial: " << suma_parcial << std::endl;

    // --- REDUCCIÓN FINAL ---
    double suma_total = 0;
    MPI_Reduce(&suma_parcial, &suma_total, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        std::cout << ">>> El producto escalar total es: " << suma_total << std::endl;
    }

    MPI_Finalize();
    return 0;
}