/* delivery_system_parte2.c
   Cocineros - Sistema concurrente
*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <string.h>

/* ------ CONFIG ------ */

#define NUM_COCINEROS 2
#define MAX_COLA_PENDIENTES 10

/* ------ PEDIDO ------ */

typedef struct {
    int id;
    int tiempo_preparacion;
    char tipo_comida[32];
} Pedido;

/* ------ COLA PENDIENTES ------ */

typedef struct {
    Pedido items[MAX_COLA_PENDIENTES];
    int frente;
    int fondo;
    int cantidad;
} ColaPendientes;

ColaPendientes cola_pendientes;

/* ------ SINCRONIZACION PENDIENTES ------ */

pthread_mutex_t mutex_cola_pendientes;
sem_t sem_pedidos_pendientes;   // pedidos disponibles
sem_t sem_espacio_pendientes;   // espacio libre

/* -----VARIABLES COMPARTIDAS (VIENEN DE PARTE REPARTIDORES)---- */

/* estructura compartida de entrega */
typedef struct {
    Pedido items[10];
    int frente;
    int fondo;
    int cantidad;
} ColaEntrega;

/* se declaran extern porque están en la parte 3 */
extern ColaEntrega cola_entrega;
extern pthread_mutex_t mutex_cola_entrega;
extern sem_t sem_pedidos_listos;
extern sem_t sem_espacio_entrega;

/* ------ FUNCION DESENCOLAR ------ */

Pedido desencolar_pendiente()
{
    Pedido p = cola_pendientes.items[cola_pendientes.frente];

    cola_pendientes.frente =
        (cola_pendientes.frente + 1) % MAX_COLA_PENDIENTES;

    cola_pendientes.cantidad--;

    return p;
}

/* ------ THREAD COCINERO ------ */

void *cocinero(void *arg)
{
    int id = *((int *)arg);
    free(arg);

    while (1)
    {
        /* espera pedido disponible */
        sem_wait(&sem_pedidos_pendientes);

        pthread_mutex_lock(&mutex_cola_pendientes);

        Pedido p = desencolar_pendiente();

        pthread_mutex_unlock(&mutex_cola_pendientes);

        /* libera espacio en cola pendientes */
        sem_post(&sem_espacio_pendientes);

        printf("[Cocinero %d] Toma pedido #%d (%s)\n",
               id, p.id, p.tipo_comida);

        /* simula preparación */
        sleep(p.tiempo_preparacion);

        printf("[Cocinero %d] Termino pedido #%d\n",
               id, p.id);

        /* espera espacio en cola de entrega */
        sem_wait(&sem_espacio_entrega);

        pthread_mutex_lock(&mutex_cola_entrega);

        cola_entrega.items[cola_entrega.fondo] = p;
        cola_entrega.fondo =
            (cola_entrega.fondo + 1) % 10;
        cola_entrega.cantidad++;

        pthread_mutex_unlock(&mutex_cola_entrega);

        /* avisa a repartidores */
        sem_post(&sem_pedidos_listos);

        printf("[Cocinero %d] Envio pedido #%d a entrega\n",
               id, p.id);
    }

    return NULL;
}

/* ------ INIT ------ */

void init_cocineros()
{
    cola_pendientes.frente = 0;
    cola_pendientes.fondo = 0;
    cola_pendientes.cantidad = 0;

    pthread_mutex_init(&mutex_cola_pendientes, NULL);

    sem_init(&sem_pedidos_pendientes, 0, 0);
    sem_init(&sem_espacio_pendientes, 0, MAX_COLA_PENDIENTES);
}

/* ------ CLEAN ------ */

void destroy_cocineros()
{
    pthread_mutex_destroy(&mutex_cola_pendientes);
    sem_destroy(&sem_pedidos_pendientes);
    sem_destroy(&sem_espacio_pendientes);
}