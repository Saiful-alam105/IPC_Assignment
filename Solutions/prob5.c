#include <stdio.h>
#include <pthread.h>

int arr[1000];
int n;
int part;
long long total = 0;

pthread_mutex_t lock;

void *worker(void *arg)
{
    int start = *(int *)arg;
    int i;

    for (i = start; i < start + part; i++) {
        pthread_mutex_lock(&lock);
        total = total + arr[i];
        pthread_mutex_unlock(&lock);
    }

    return NULL;
}

int main()
{
    pthread_t t[4];
    int start[4];
    int i;

    scanf("%d", &n);

    for (i = 0; i < n; i++) {
        scanf("%d", &arr[i]);
    }

    part = n / 4;

    pthread_mutex_init(&lock, NULL);

    for (i = 0; i < 4; i++) {
        start[i] = i * part;
        pthread_create(&t[i], NULL, worker, &start[i]);
    }

    for (i = 0; i < 4; i++) {
        pthread_join(t[i], NULL);
    }

    printf("[System] Total transactions: %lld\n", total);

    pthread_mutex_destroy(&lock);

    return 0;
}
