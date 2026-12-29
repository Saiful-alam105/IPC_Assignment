#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>

int beds_in_use = 0;

sem_t bed;
pthread_mutex_t lock;

void *patient(void *arg)
{
    int id = *(int *)arg;

    sem_wait(&bed);

    pthread_mutex_lock(&lock);
    beds_in_use++;
    printf("[Patient %d] Admitted. Beds in use: %d\n", id, beds_in_use);
    pthread_mutex_unlock(&lock);

    sleep(1);
    printf("[Patient %d] Discharged.\n", id);

    pthread_mutex_lock(&lock);
    beds_in_use--;
    pthread_mutex_unlock(&lock);

    sem_post(&bed);

    return NULL;
}

int main()
{
    int B, P;
    int i;

    scanf("%d %d", &B, &P);

    pthread_t thread[P];
    int id[P];

    sem_init(&bed, 0, B);
    pthread_mutex_init(&lock, NULL);

    for (i = 0; i < P; i++) {
        id[i] = i + 1;
        pthread_create(&thread[i], NULL, patient, &id[i]);
    }

    for (i = 0; i < P; i++) {
        pthread_join(thread[i], NULL);
    }

    printf("[Hospital] All patients treated.\n");

    sem_destroy(&bed);
    pthread_mutex_destroy(&lock);

    return 0;
}
