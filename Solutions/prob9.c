#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>

int shelf = 0;
int shelf_size = 0;
int loaves_per_baker = 0;
int baked = 0;
int consumed = 0;
int shop_closed = 0;

sem_t empty, filled;
pthread_mutex_t lock;

void *baker(void *arg)
{
    int id = *(int *)arg;
    int i;

    for (i = 0; i < loaves_per_baker; i++) {
        sem_wait(&empty);

        pthread_mutex_lock(&lock);
        shelf++;
        baked++;
        printf("[Baker %d] Baked loaf #%d. Shelf: %d/%d\n", id, baked, shelf, shelf_size);
        pthread_mutex_unlock(&lock);

        sem_post(&filled);
    }

    return NULL;
}

void *customer(void *arg)
{
    int id = *(int *)arg;

    while (1) {
        sem_wait(&filled);

        pthread_mutex_lock(&lock);

        if (shop_closed && shelf == 0) {
            pthread_mutex_unlock(&lock);
            break;
        }

        shelf--;
        consumed++;
        printf("[Customer %d] Took a loaf. Shelf: %d/%d\n", id, shelf, shelf_size);

        pthread_mutex_unlock(&lock);

        sem_post(&empty);
    }

    return NULL;
}

int main()
{
    int P, C, S, N;
    int i;

    scanf("%d %d %d %d", &P, &C, &S, &N);

    shelf_size = S;
    loaves_per_baker = N;

    pthread_t baker_thread[P];
    pthread_t customer_thread[C];
    int baker_id[P];
    int customer_id[C];

    sem_init(&empty, 0, S);
    sem_init(&filled, 0, 0);
    pthread_mutex_init(&lock, NULL);

    for (i = 0; i < C; i++) {
        customer_id[i] = i + 1;
        pthread_create(&customer_thread[i], NULL, customer, &customer_id[i]);
    }

    for (i = 0; i < P; i++) {
        baker_id[i] = i + 1;
        pthread_create(&baker_thread[i], NULL, baker, &baker_id[i]);
    }

    for (i = 0; i < P; i++) {
        pthread_join(baker_thread[i], NULL);
    }

    pthread_mutex_lock(&lock);
    shop_closed = 1;
    pthread_mutex_unlock(&lock);

    for (i = 0; i < C; i++) {
        sem_post(&filled);
    }

    for (i = 0; i < C; i++) {
        pthread_join(customer_thread[i], NULL);
    }

    printf("[Bakery] Done. Total loaves baked: %d\n", baked);

    sem_destroy(&empty);
    sem_destroy(&filled);
    pthread_mutex_destroy(&lock);

    return 0;
}
