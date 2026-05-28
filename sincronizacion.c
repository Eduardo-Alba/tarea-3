/*
 * Programa: sincronizacion.c
 * Autor: Eduardo
 * Curso: Sistemas Operativos
 * Descripcion: Demostracion de exclusion mutua mediante secciones criticas
 *              y semaforos POSIX. Cinco hilos incrementan una variable
 *              compartida 1000 veces cada uno. El resultado esperado es 5000.
 *
 * Compilacion: gcc -Wall -O2 -pthread sincronizacion.c -o sincronizacion
 * Ejecucion:   ./sincronizacion
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

#define NUM_HILOS       5
#define ITERACIONES     1000

/* Recurso compartido entre todos los hilos */
static long contador_compartido = 0;

/* Semaforo binario que protege la seccion critica */
static sem_t semaforo;

/*
 * Funcion ejecutada por cada hilo.
 * Cada hilo intenta entrar a la seccion critica, incrementa el
 * contador y luego libera el acceso para los demas hilos.
 */
void *tarea_incremento(void *arg)
{
    long id_hilo = (long)arg;

    for (int i = 0; i < ITERACIONES; i++) {
        /* sem_wait: espera (P). Si el semaforo es 0, el hilo se bloquea */
        sem_wait(&semaforo);

        /* ===== INICIO DE LA SECCION CRITICA ===== */
        contador_compartido = contador_compartido + 1;
        /* =====  FIN DE LA SECCION CRITICA  ===== */

        /* sem_post: senal (V). Incrementa el semaforo y despierta a otro hilo */
        sem_post(&semaforo);
    }

    printf("[Hilo %ld] Termino sus %d incrementos.\n", id_hilo, ITERACIONES);
    return NULL;
}

int main(void)
{
    pthread_t hilos[NUM_HILOS];
    int resultado;

    /*
     * Inicializacion del semaforo:
     *   - segundo parametro = 0  -> compartido entre hilos del mismo proceso
     *   - tercer  parametro = 1  -> valor inicial: solo un hilo puede entrar
     * Esto convierte al semaforo en un mutex binario.
     */
    if (sem_init(&semaforo, 0, 1) != 0) {
        perror("Error al inicializar el semaforo");
        exit(EXIT_FAILURE);
    }

    printf("=== Programa de sincronizacion con semaforos POSIX ===\n");
    printf("Hilos: %d  |  Incrementos por hilo: %d\n", NUM_HILOS, ITERACIONES);
    printf("Valor esperado: %d\n\n", NUM_HILOS * ITERACIONES);

    /* Creacion de los hilos */
    for (long i = 0; i < NUM_HILOS; i++) {
        resultado = pthread_create(&hilos[i], NULL, tarea_incremento, (void *)i);
        if (resultado != 0) {
            perror("Error al crear el hilo");
            exit(EXIT_FAILURE);
        }
    }

    /* Espera a que todos los hilos terminen */
    for (int i = 0; i < NUM_HILOS; i++) {
        pthread_join(hilos[i], NULL);
    }

    /* Liberacion de recursos del semaforo */
    sem_destroy(&semaforo);

    printf("\n--------------------------------------------------\n");
    printf("Valor final del contador compartido: %ld\n", contador_compartido);
    printf("Valor esperado:                      %d\n", NUM_HILOS * ITERACIONES);

    if (contador_compartido == NUM_HILOS * ITERACIONES) {
        printf("Resultado: SINCRONIZACION CORRECTA\n");
    } else {
        printf("Resultado: CONDICION DE CARRERA DETECTADA\n");
    }
    printf("--------------------------------------------------\n");

    return EXIT_SUCCESS;
}
