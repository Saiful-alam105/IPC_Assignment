#include <stdio.h>
#include <pthread.h>

int tickets = 0;

pthread_mutex_t lock;

void *agent(void *arg)
{
    int id = *(int *)arg;

    while (1) {
        pthread_mutex_lock(&lock);

        if (tickets > 0) {
            tickets--;
            printf("[Agent %d] Sold ticket. Remaining: %d\n", id, tickets);
            pthread_mutex_unlock(&lock);
        }
        else {
            printf("[Agent %d] No tickets left.\n", id);
            pthread_mutex_unlock(&lock);
            break;
        }
    }

    return NULL;
}

int main()
{
    int t, a;
    int i;

    scanf("%d %d", &t, &a);
    tickets = t;

    pthread_t thread[a];
    int id[a];

    pthread_mutex_init(&lock, NULL);

    for (i = 0; i < a; i++) {
        id[i] = i + 1;
        pthread_create(&thread[i], NULL, agent, &id[i]);
    }

    for (i = 0; i < a; i++) {
        pthread_join(thread[i], NULL);
    }

    printf("[System] Final ticket count: %d\n", tickets);

    pthread_mutex_destroy(&lock);

    return 0;
}
