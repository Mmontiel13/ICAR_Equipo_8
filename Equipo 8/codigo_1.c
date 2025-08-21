#include <stdio.h>       // Para printf
#include <pthread.h>     // Para usar hilos (pthread)

// Función que ejecutará cada hilo
void* imprimir_mensaje(void* arg) {
    // El argumento es un puntero genérico (void*), lo convertimos a int*
    int id = *(int*)arg;

    // Imprimir el mensaje identificando el hilo
    printf("Hola desde el hilo %d\n", id);

    // Un hilo debe retornar NULL si no devuelve nada
    return NULL;
}

int main() {
    pthread_t hilos[4];  // Arreglo para guardar los identificadores de 4 hilos
    int ids[4];          // Arreglo con los IDs que pasaremos como argumento a cada hilo

    // Crear 4 hilos
    for (int i = 0; i < 4; i++) {
        ids[i] = i;  // Asignamos un ID diferente a cada hilo
        // Creamos el hilo i y le pasamos la dirección de ids[i] como argumento
        pthread_create(&hilos[i], NULL, imprimir_mensaje, &ids[i]);
    }

    // Esperar a que todos los hilos terminen
    for (int i = 0; i < 4; i++) {
        pthread_join(hilos[i], NULL);  // Espera a que el hilo i termine
    }

    // Mensaje final cuando todos los hilos han terminado
    printf("Todos los hilos han terminado.\n");

    return 0;
}