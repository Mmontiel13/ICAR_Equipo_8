#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h> // para sleep


pthread_mutex_t mutex; // para proteger acceso al arreglo
int valores[10];
int indice_consumo = 0; 

void *generarValores(void *arg){
    // Inicializar semilla para numeros aleatorios
    srand(time(NULL));

    for (int i = 0; i < 10; i++)
    {
        valores[i] = rand() % 100; // valores aleatorios entre 0 y 99
    }

    pthread_exit(NULL); // terminar hilo
}

void *consumirValores(void *arg){

    int id = *((int*) arg);

    // para que siempre se ejecute
    while (1)
    {
        pthread_mutex_lock(&mutex);

        // Revisar si aún quedan elementos por consumir
        if (indice_consumo >= 10) {
            pthread_mutex_unlock(&mutex);
            break; // Ya no hay más trabajo
        }

        int i = indice_consumo;
        if (valores[i] > 0) {
            valores[i]--;
            // printf("Consumidor %d decrementa arreglo[%d] = %d\n", id, i, valores[i]);

            // Si llegó a 0, pasar al siguiente índice
            if (valores[i] == 0) {
                indice_consumo++;
            }
        }
        pthread_mutex_unlock(&mutex);
        usleep(100000); // dormir 0.1s para ver mejor el efecto
    }
    pthread_exit(NULL);
}

int main(){
    pthread_t vendedor, consumidor_1, consumidor_2;
    pthread_mutex_init(&mutex, NULL);

    int id1 = 1;
    int id2 = 2;

    // Crear hilo que llena el arreglo
    pthread_create(&vendedor, NULL, generarValores, NULL);
    // Esperar a que el hilo termine
    pthread_join(vendedor, NULL);

    // Imprimir el arreglo lleno por el hilo
    printf("Arreglo lleno con valores aleatorios:\n");
    // Línea superior
    printf("+----+----+----+----+----+----+----+----+----+----+\n");
    // Valores dentro de la tabla
    printf("|");
    for (int i = 0; i < 10; i++)
    {
        printf(" %2d |", valores[i]);
    }
    printf("\n");
    // Línea inferior
    printf("+----+----+----+----+----+----+----+----+----+----+\n");


    // Crear hilo que decrementa arreglo[0]
    pthread_create(&consumidor_1, NULL, consumirValores, &id1);
    pthread_create(&consumidor_2, NULL, consumirValores, &id2);
    // Esperar a que termine
    pthread_join(consumidor_1, NULL);
    pthread_join(consumidor_2, NULL);

    pthread_mutex_destroy(&mutex);

    // Línea superior
    printf("+----+----+----+----+----+----+----+----+----+----+\n");
    // Valores dentro de la tabla
    printf("|");
    for (int i = 0; i < 10; i++)
    {
        printf(" %2d |", valores[i]);
    }
    printf("\n");
    // Línea inferior
    printf("+----+----+----+----+----+----+----+----+----+----+\n");
    return 0;
}
