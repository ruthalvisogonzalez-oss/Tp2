/* delivery_system_parte3.c
   Parte 3: Repartidores
   Autor: Romi
   Materia: Lenguajes de Programacion III
*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <string.h>

/* ── Constantes configurables ── */
#define NUM_REPARTIDORES     2
#define MAX_COLA_ENTREGA    10
#define TIEMPO_ENTREGA_MAX   3   /* segundos max simulados */

/* ── Estructura de pedido ── */
typedef struct {
    int  id;
    int  tiempo_preparacion;
    char tipo_comida[32];
} Pedido;

/* ── Cola de "listos para entrega" (definida aqui, compartida con partes 1 y 2) ── */
typedef struct {
    Pedido  items[MAX_COLA_ENTREGA];
    int     frente;
    int     fondo;
    int     cantidad;
} ColaEntrega;

ColaEntrega cola_entrega;

/* ── Sincronizacion ── */
pthread_mutex_t mutex_cola_entrega;
sem_t           sem_pedidos_listos;   /* cuantos pedidos hay listos */
sem_t           sem_espacio_entrega;  /* espacio disponible en la cola */

/* ── Contador de pedidos entregados ── */
int total_entregados = 0;
pthread_mutex_t mutex_contador;

/* ── Funciones de cola ── */
void encolar_entrega(Pedido p) {
    cola_entrega.items[cola_entrega.fondo] = p;
    cola_entrega.fondo = (cola_entrega.fondo + 1) % MAX_COLA_ENTREGA;
    cola_entrega.cantidad++;
}

Pedido desencolar_entrega() {
    Pedido p = cola_entrega.items[cola_entrega.frente];
    cola_entrega.frente = (cola_entrega.frente + 1) % MAX_COLA_ENTREGA;
    cola_entrega.cantidad--;
    return p;
}

/* ── Thread repartidor ── */
void *repartidor(void *arg) {
    int id_repartidor = *((int *)arg);
    free(arg);

    while (1) {

        /* espera hasta que haya un pedido listo */
        sem_wait(&sem_pedidos_listos);

        /* toma el pedido de la cola con exclusion mutua */
        pthread_mutex_lock(&mutex_cola_entrega);
        Pedido p = desencolar_entrega();
        pthread_mutex_unlock(&mutex_cola_entrega);

        /* libera un espacio en la cola para los cocineros */
        sem_post(&sem_espacio_entrega);

        printf("[Repartidor %d] Retiro pedido #%d (%s) - iniciando entrega...\n",
               id_repartidor, p.id, p.tipo_comida);

        /* simula el tiempo de entrega */
        int demora = (rand() % TIEMPO_ENTREGA_MAX) + 1;
        sleep(demora);

        printf("[Repartidor %d] Pedido #%d entregado en %d seg.\n",
               id_repartidor, p.id, demora);

        /* actualiza el contador global de entregados */
        pthread_mutex_lock(&mutex_contador);
        total_entregados++;
        int entregados_hasta_ahora = total_entregados;
        pthread_mutex_unlock(&mutex_contador);

        printf("[Sistema]      Total de pedidos entregados hasta ahora: %d\n",
               entregados_hasta_ahora);
    }

    return NULL;
}

/* ── Inicializacion (la llaman TODOS los modulos, o solo main) ── */
void init_sincronizacion() {
    cola_entrega.frente   = 0;
    cola_entrega.fondo    = 0;
    cola_entrega.cantidad = 0;

    pthread_mutex_init(&mutex_cola_entrega, NULL);
    pthread_mutex_init(&mutex_contador,     NULL);

    sem_init(&sem_pedidos_listos,  0, 0);                /* empieza vacia */
    sem_init(&sem_espacio_entrega, 0, MAX_COLA_ENTREGA); /* capacidad total */
}

void destroy_sincronizacion() {
    pthread_mutex_destroy(&mutex_cola_entrega);
    pthread_mutex_destroy(&mutex_contador);
    sem_destroy(&sem_pedidos_listos);
    sem_destroy(&sem_espacio_entrega);
}

/* ── Main de prueba (solo para testear tu parte de forma aislada) ── */
int main() {
    srand(42);

    init_sincronizacion();

    /* inyecta pedidos ficticios para probar sin las partes 1 y 2 */
    for (int i = 0; i < 5; i++) {
        Pedido p;
        p.id = i + 1;
        p.tiempo_preparacion = 2;
        strcpy(p.tipo_comida, i % 2 == 0 ? "Pizza" : "Hamburguesa");

        pthread_mutex_lock(&mutex_cola_entrega);
        encolar_entrega(p);
        pthread_mutex_unlock(&mutex_cola_entrega);

        sem_post(&sem_pedidos_listos);
        printf("[Test] Pedido #%d insertado en cola de entrega.\n", p.id);
    }

    /* lanza los threads repartidores */
    pthread_t hilos[NUM_REPARTIDORES];

    for (int i = 0; i < NUM_REPARTIDORES; i++) {
        int *id = malloc(sizeof(int));
        *id = i + 1;
        pthread_create(&hilos[i], NULL, repartidor, id);
    }

    for (int i = 0; i < NUM_REPARTIDORES; i++) {
        pthread_join(hilos[i], NULL);
    }

    destroy_sincronizacion();
    return 0;
}