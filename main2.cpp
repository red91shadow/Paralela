// vamos a programar la suma de vectores punto ocupando MPI punto a punto
#include <iostream>
#include <vector>
#include <mpi.h>

// main program
int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int N;
    // Proceso 0 obtiene el tamaño del vector
    if (rank == 0)
    {
        if (argc > 1)
        {
            N = std::stoi(argv[1]);
        }
        else
        {
            std::cout << "Ingrese el tamaño del vector: ";
            std::cin >> N;
        }
    }
    
    // Broadcast del tamaño a todos los procesos
    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);
    
    int n_local = N / size; // Cuántos elementos le tocan a cada proceso

    // Buffers locales para que cada proceso trabaje
    std::vector<double> x_local(n_local);
    std::vector<double> y_local(n_local);

    // Solo el Proceso 0 tiene los datos completos
    if (rank == 0)
    {
        std::vector<double> X(N), Y(N);
        
        // Inicializar vectores de forma general
        for (int i = 0; i < N; i++)
        {
            X[i] = i + 1;
            Y[i] = 1;
        }

        // Proceso 0 copia sus propios datos
        for (int i = 0; i < n_local; i++)
        {
            x_local[i] = X[i];
            y_local[i] = Y[i];
        }

        // Enviar datos a los demás procesos usando Send
        for (int dest = 1; dest < size; dest++)
        {
            int offset = dest * n_local;
            MPI_Send(&X[offset], n_local, MPI_DOUBLE, dest, 0, MPI_COMM_WORLD);
            MPI_Send(&Y[offset], n_local, MPI_DOUBLE, dest, 1, MPI_COMM_WORLD);
        }
    }
    else
    {
        // Los otros procesos reciben sus datos usando Recv
        MPI_Recv(x_local.data(), n_local, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(y_local.data(), n_local, MPI_DOUBLE, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    // --- CÁLCULO LOCAL ---
    double suma_parcial = 0;
    for (int i = 0; i < n_local; i++)
    {
        suma_parcial += x_local[i] * y_local[i];
    }
    std::cout << "Proceso " << rank << " calculo suma parcial: " << suma_parcial << std::endl;

    // --- REDUCCIÓN FINAL usando punto a punto ---
    if (rank == 0)
    {
        double suma_total = suma_parcial;
        // Recibir las sumas parciales de todos los demás procesos
        for (int source = 1; source < size; source++)
        {
            double suma_recibida;
            MPI_Recv(&suma_recibida, 1, MPI_DOUBLE, source, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            suma_total += suma_recibida;
        }
        std::cout << ">>> El producto escalar total es: " << suma_total << std::endl;
    }
    else
    {
        // Los demás procesos envían su suma parcial al proceso 0
        MPI_Send(&suma_parcial, 1, MPI_DOUBLE, 0, 2, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}