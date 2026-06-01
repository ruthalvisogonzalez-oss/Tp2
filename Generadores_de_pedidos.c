/* delivery_system_parte1.c
   Parte 1: Productores / Generadores de Pedidos
   Autor: Ruth_Alviso
*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <string.h>


#define NUM_PRODUCTORES       2
#define MAX_COLA_PENDIENTES  10
#define TIEMPO_PROD_MAX       3   

typedef struct {
    int  id;
    int  tiempo_preparacion;
    char tipo_comida[32];
} Pedido;

typedef struct {
    Pedido items[MAX_COLA_PENDIENTES];
    int    frente;
    int    fondo;
    int    cantidad;
} ColaPendientes;

extern ColaPendientes cola_pendientes;
extern pthread_mutex_t mutex_cola_pendientes;
extern sem_t           sem_pedidos_pendientes; 
extern sem_t           sem_espacio_pendientes; 

int contador_global_id = 0;     
pthread_mutex_t mutex_id_global;

void encolar_pendiente(Pedido p) {
    cola_pendientes.items[cola_pendientes.fondo] = p;
    cola_pendientes.fondo = (cola_pendientes.fondo + 1) % MAX_COLA_PENDIENTES;
    cola_pendientes.cantidad++;
}

void *productor(void *arg) {
    int id_productor = *((int *)arg);
    free(arg);

    const char *comidas[] = {"Pizza", "Hamburguesa", "Lomito", "Empanadas", "Sushi"};
    int total_comidas = 5;

    while (1) {
        int espera = (rand() % TIEMPO_PROD_MAX) + 1;
        sleep(espera);

        Pedido nuevo_pedido;
        
        pthread_mutex_lock(&mutex_id_global);
        contador_global_id++;
        nuevo_pedido.id = contador_global_id;
        pthread_mutex_unlock(&mutex_id_global);

        nuevo_pedido.tiempo_preparacion = (rand() % 4) + 2; // Entre 2 y 5 segundos de preparación
        strcpy(nuevo_pedido.tipo_comida, comidas[rand() % total_comidas]);

        
        sem_wait(&sem_espacio_pendientes);

        pthread_mutex_lock(&mutex_cola_pendientes);
        
        encolar_pendiente(nuevo_pedido);
        
        pthread_mutex_unlock(&mutex_cola_pendientes);

        sem_post(&sem_pedidos_pendientes);

        printf("[Productor %d] Generó pedido #%d (%s) - Prep: %d seg.\n",
               id_productor, nuevo_pedido.id, nuevo_pedido.tipo_comida, nuevo_pedido.tiempo_preparacion);
    }

    return NULL;
}

ColaPendientes cola_pendientes;
pthread_mutex_t mutex_cola_pendientes;
sem_t           sem_pedidos_pendientes;
sem_t           sem_espacio_pendientes;

void init_local_test() {
    cola_pendientes.frente   = 0;
    cola_pendientes.fondo    = 0;
    cola_pendientes.cantidad = 0;

    pthread_mutex_init(&mutex_cola_pendientes, NULL);
    pthread_mutex_init(&mutex_id_global, NULL);

    sem_init(&sem_pedidos_pendientes, 0, 0);
    sem_init(&sem_espacio_pendientes, 0, MAX_COLA_PENDIENTES);
}

void destroy_local_test() {
    pthread_mutex_destroy(&mutex_cola_pendientes);
    pthread_mutex_destroy(&mutex_id_global);
    sem_destroy(&sem_pedidos_pendientes);
    sem_destroy(&sem_espacio_pendientes);
}

int main() {
    srand(1234);
    printf("=== Iniciando Test de la Parte 1 (Productores) ===\n");
    
    init_local_test();

    pthread_t hilos[NUM_PRODUCTORES];

    for (int i = 0; i < NUM_PRODUCTORES; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&hilos[i], NULL, productor, id);
    }

    for (int i = 0; i < 5; i++) {
        sleep(4);
        sem_wait(&sem_pedidos_pendientes); // Espera que un productor meta algo
        
        pthread_mutex_lock(&mutex_cola_pendientes);
        Pedido p = cola_pendientes.items[cola_pendientes.frente];
        cola_pendientes.frente = (cola_pendientes.frente + 1) % MAX_COLA_PENDIENTES;
        cola_pendientes.cantidad--;
        pthread_mutex_unlock(&mutex_cola_pendientes);
        
        sem_post(&sem_espacio_pendientes); // Libera espacio
        printf("[Test Cocinero Fantasma] Consumió pedido #%d de la cola para que no se sature.\n", p.id);
    }

    printf("=== Fin de la simulación de prueba ===\n");
    destroy_local_test();
    return 0;
}