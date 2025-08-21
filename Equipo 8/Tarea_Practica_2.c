#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <time.h>

#define N 10   // tamaño de la cola

int cola[N];
int inicio = 0, fin = 0;

pthread_mutex_t mutex; // para proteger el acceso
sem_t espacios;   // cuántos espacios libres hay
sem_t elementos;  // cuántos elementos hay en la cola

// ===============================
// Función para imprimir la cola
// ===============================
void imprimirCola() {
    printf("+----+----+----+----+----+----+----+----+----+----+\n");
    printf("|");
    for (int i = 0; i < N; i++) {
        printf(" %2d |", cola[i]);
    }
    printf("\n");
    printf("+----+----+----+----+----+----+----+----+----+----+\n");
}

// ===============================
// Productor
// ===============================
void* productor(void* arg) {
    for (;;) {
        int num = rand() % 9 + 1; // valor entre 1 y 9

        sem_wait(&espacios);               // esperar espacio
        pthread_mutex_lock(&mutex); // entrar a sección crítica

        cola[fin] = num;
        printf("Productor genera %d en cola[%d]\n", num, fin);
        fin = (fin + 1) % N;

        imprimirCola();

        pthread_mutex_unlock(&mutex); // salir de sección crítica
        sem_post(&elementos);              // indicar que hay un nuevo elemento

        sleep(1); // simula tiempo de producción
    }
    pthread_exit(NULL);
}

// ===============================
// Consumidor
// ===============================
void* consumidor(void* arg) {
    int id = *((int*)arg);

    for (;;) {
        sem_wait(&elementos);   // tomar un elemento disponible

        pthread_mutex_lock(&mutex);// entrar a sección crític
        int pos = inicio;       // posición que este consumidor trabajará
        pthread_mutex_unlock(&mutex);// salir de sección crítica

        // Decrementar hasta que llegue a 0
        while (1) {
            pthread_mutex_lock(&mutex);// entrar a sección crític
            if (cola[pos] > 0) {
                cola[pos]--;
                printf("Consumidor %d decrementa cola[%d] = %d\n", id, pos, cola[pos]);
                imprimirCola();
            }
            if (cola[pos] == 0) {
                printf("Consumidor %d agotó cola[%d]\n", id, pos);
                inicio = (inicio + 1) % N; // avanzar al siguiente
                pthread_mutex_unlock(&mutex);
                sem_post(&espacios);       // liberar espacio
                break; // salir del while interno
            }
            pthread_mutex_unlock(&mutex); // salir de sección crítica

            usleep(150000); // simula tiempo de consumo
        }
    }

    pthread_exit(NULL);
}

// ===============================
// MAIN
// ===============================
int main() {
    srand(time(NULL));
    pthread_t hiloProductor, hilosConsumidores[2]; //hilos que utilizamos
    int ids[2] = {1, 2}; //indicadores

    pthread_mutex_init(&mutex, NULL); //argumentos: puntero tipo mutex y atributos, si es null son nulos, regresa 0 si es correcta
    sem_init(&espacios, 0, N);   // al inicio hay N espacios vacíos argumentos: puntero tipo semaforo, si es compartido el entre procesos, valor inicial del semaforo
    sem_init(&elementos, 0, 0);  // no hay elementos

    // Crear hilos
    pthread_create(&hiloProductor, NULL, productor, NULL);
    pthread_create(&hilosConsumidores[0], NULL, consumidor, &ids[0]);
    pthread_create(&hilosConsumidores[1], NULL, consumidor, &ids[1]);

    pthread_join(hiloProductor, NULL);
    pthread_join(hilosConsumidores[0], NULL);
    pthread_join(hilosConsumidores[1], NULL);

    pthread_mutex_destroy(&mutex);
    sem_destroy(&espacios);
    sem_destroy(&elementos);

    return 0;
}
