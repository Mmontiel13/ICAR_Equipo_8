#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

typedef struct {
    int** matriz_A;
    int** matriz_B;
    int** matriz_C;
    int N; //Filas de A
    int M; //Columnas de A y filas de B
    int Z; //Columnas de B
    int fila_inicio;     // Índice de fila donde empieza a trabajar el hilo
    int fila_fin;        // Índice de fila donde termina
} DatosHilo;

//funciones para manejar las matrices
int** asignar_memoria(int filas, int columnas) {
    int** matriz = (int**)malloc(filas * sizeof(int*));
    if(matriz == NULL) {
        fprintf(stderr, "Error al asignar memoria para la matriz.\n");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < filas; i++) {
        matriz[i] = (int*)malloc(columnas * sizeof(int));
        if (matriz[i] == NULL) {
            fprintf(stderr, "Error al asignar memoria para la matriz.\n");
            exit(EXIT_FAILURE);
        }
    }
    return matriz;
}

void liberar_memoria(int** matriz, int filas) {
    for (int i = 0; i < filas; i++) {
        free(matriz[i]);
    }
    free(matriz);
}

// void leer_matrices(FILE* archivo, int** matriz_A, int** matriz_B, int N_A, int M_A, int M_B, int Z_B) {
//     for (int i = 0; i < N_A; i++) {
//         for (int j = 0; j < M_A; j++) {
//             if (fscanf(archivo, "%d", &matriz_A[i][j]) != 1) {
//                 fprintf(stderr, "Error al leer la matriz A desde el archivo.\n");
//                 exit(EXIT_FAILURE);
//             }
//         }
//     }

//     for (int i = 0; i < M_B; i++) {
//         for (int j = 0; j < Z_B; j++) {
//             if (fscanf(archivo, "%d", &matriz_B[i][j]) != 1) {
//                 fprintf(stderr, "Error al leer la matriz B desde el archivo.\n");
//                 exit(EXIT_FAILURE);
//             }
//         }
//     }
// }

void imprimir_matriz(int** matriz, int filas, int columnas) {
    for (int i = 0; i < filas; i++) {
        for (int j = 0; j < columnas; j++) {
            printf("%d ", matriz[i][j]);
        }
        printf("\n");
    }
}

//Multiplicacion secuencial
void multiplicar_secuencial(int** A, int** B, int** C, int N, int M, int Z) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < Z; j++) {
            C[i][j] = 0;
            for (int k = 0; k < M; k++) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
}

//Multiplicacion paralela
void* multiplicar_paralela(void* arg) {
    DatosHilo* datos = (DatosHilo*)arg;
    
    for (int i = datos->fila_inicio; i < datos->fila_fin; i++) {
        for (int j = 0; j < datos->Z; j++) {
            datos->matriz_C[i][j] = 0;
            for (int k = 0; k < datos->M; k++) {
                datos->matriz_C[i][j] += datos->matriz_A[i][k] * datos->matriz_B[k][j];
            }
        }
    }
    return NULL;
}

int main() {
    char nombre_archivo[100];
    int num_hilos;

    // Pedir al usuario el nombre del archivo y el número de hilos
    printf("Nombre del archivo: ");
    scanf("%s", nombre_archivo);

    printf("Número de hilos a usar: ");
    scanf("%d", &num_hilos);

    // Abrir el archivo
    FILE* archivo = fopen(nombre_archivo, "r");
    if (!archivo) {
        perror("No se pudo abrir el archivo");
        return 1;
    }

    int N_A, M_A, M_B, Z_B;
    // Leer dimenciones de las matrices
    fscanf(archivo, "%d %d", &N_A, &M_A);
    int** matriz_A = asignar_memoria(N_A, M_A);
    for(int i=0; i<N_A; i++){
        for(int j=0; j<M_A; j++){
            if(fscanf(archivo, "%d", &matriz_A[i][j]) != 1){
                fprintf(stderr, "Error al leer la matriz A desde el archivo.\n");
                fclose(archivo);
                liberar_memoria(matriz_A, N_A);
                exit(EXIT_FAILURE);
            }
        }
    }

    if(fscanf(archivo, "%d %d", &M_B, &Z_B) != 2){
        fprintf(stderr, "Error al leer las dimensiones de la matriz B desde el archivo.\n");
        fclose(archivo);
        liberar_memoria(matriz_A, N_A);
        exit(EXIT_FAILURE);
    }

    //verificar si las matrices son compatibles
    if(M_A != M_B) {
        printf("Las matrices no son compatibles para la multiplicación.\n");
        fclose(archivo);
        liberar_memoria(matriz_A, N_A);
        return 1;
    }

    int** matriz_B = asignar_memoria(M_B, Z_B);
    int** matriz_C = asignar_memoria(N_A, Z_B);

    for(int i=0; i<M_B; i++){
        for(int j=0; j<Z_B; j++){
            if(fscanf(archivo, "%d", &matriz_B[i][j]) != 1){
                fprintf(stderr, "Error al leer la matriz B desde el archivo.\n");
                fclose(archivo);
                liberar_memoria(matriz_A, N_A);
                liberar_memoria(matriz_B, M_B);
                exit(EXIT_FAILURE);
            }
        }
    }
    
    fclose(archivo);  // Cerrar el archivo

    //----- Multiplicación Secuencial -----
    clock_t inicio_secuencial = clock();
    multiplicar_secuencial(matriz_A, matriz_B, matriz_C, N_A, M_A, Z_B);
    clock_t fin_secuencial = clock();
    double tiempo_secuencial = (double)(fin_secuencial - inicio_secuencial) / CLOCKS_PER_SEC;
    printf("\n-- Resultado de la multiplicacion --");
    printf("\nTiempo de ejecucion secuencial: %.6f segundos\n", tiempo_secuencial);
    
    //----- Multiplicacion Paralela -----
    pthread_t hilos[num_hilos];
    DatosHilo datos[num_hilos];
    int filas_por_hilo = N_A / num_hilos;
    int resto = N_A % num_hilos;
    int fila_actual = 0;

    clock_t inicio_paralelo = clock();
    for (int i = 0; i < num_hilos; i++) {
        datos[i].matriz_A = matriz_A;
        datos[i].matriz_B = matriz_B;
        datos[i].matriz_C = matriz_C;
        datos[i].N = N_A;
        datos[i].M = M_A;
        datos[i].Z = Z_B;
        datos[i].fila_inicio = fila_actual;
        datos[i].fila_fin = fila_actual + filas_por_hilo + (i < resto ? 1 : 0);
        pthread_create(&hilos[i], NULL, multiplicar_paralela, &datos[i]);
        fila_actual = datos[i].fila_fin;
    }

    for (int i = 0; i < num_hilos; i++){
        pthread_join(hilos[i], NULL);
    }

    clock_t fin_paralelo = clock();
    double tiempo_paralelo = (double)(fin_paralelo - inicio_paralelo) / CLOCKS_PER_SEC;
    printf("\nTiempo de ejecucion paralelo: %.6f segundos\n", tiempo_paralelo);

    //Mostrar resultados
    // printf("\nResultado de la multiplicación:\n");
    // imprimir_matriz(matriz_C, N_A, Z_B);

    // Liberar memoria
    liberar_memoria(matriz_A, N_A);
    liberar_memoria(matriz_B, M_A);
    liberar_memoria(matriz_C, N_A);

    return 0;
}