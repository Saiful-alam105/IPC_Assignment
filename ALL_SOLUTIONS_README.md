# IPC & Concurrency Assignment — All C Solutions

All 10 C programs for the Operating Systems IPC & Concurrency assignment, collected in one file.

Compile example: `gcc -o prob1 Solutions/prob1.c -pthread` (Linux/macOS/WSL).

---

## Problem 1 — Boot Sequence

`Solutions/prob1.c` · fork, wait

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int rc = fork();

    if (rc > 0) {
        wait(NULL);
        printf("[Network] Service started.\n");
    }
    else if (rc == 0) {
        printf("[Storage] Mounting drives...\n");
        sleep(2);
        printf("[Storage] Ready.\n");
    }

    return 0;
}
```

---

## Problem 2 — Worker Farm

`Solutions/prob2.c` · fork loop, wait

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int n, i;
    int rc;

    scanf("%d", &n);

    for (i = 0; i < n; i++) {
        rc = fork();

        if (rc == 0) {
            printf("[Worker %d] Processing chunk %d.\n", i + 1, i + 1);
            return 0;
        }
    }

    for (i = 0; i < n; i++) {
        wait(NULL);
    }

    printf("[Manager] All chunks processed.\n");

    return 0;
}
```

---

## Problem 3 — Temperature Reporter

`Solutions/prob3.c` · fork, pipe

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int p[2];
    int temp = 0;
    int rc;

    pipe(p);

    rc = fork();

    if (rc > 0) {
        close(p[1]);
        read(p[0], &temp, sizeof(int));
        close(p[0]);
        wait(NULL);
        printf("[Display] Current temperature: %d°C\n", temp);
    }
    else if (rc == 0) {
        close(p[0]);
        scanf("%d", &temp);
        write(p[1], &temp, sizeof(int));
        close(p[1]);
    }

    return 0;
}
```

---

## Problem 4 — Remote Calculator

`Solutions/prob4.c` · fork, two pipes, string messages

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int p2c[2], c2p[2];
    int a = 0, b = 0, result = 0;
    char msg[100];
    char buffer[100];
    int rc;

    pipe(p2c);
    pipe(c2p);

    rc = fork();

    if (rc > 0) {
        close(p2c[0]);
        close(c2p[1]);

        scanf("%d %d", &a, &b);
        sprintf(msg, "%d %d", a, b);
        write(p2c[1], msg, strlen(msg) + 1);
        close(p2c[1]);

        read(c2p[0], buffer, sizeof(buffer));
        close(c2p[0]);
        wait(NULL);

        result = atoi(buffer);
        printf("[Client] Result: %d + %d = %d\n", a, b, result);
    }
    else if (rc == 0) {
        close(p2c[1]);
        close(c2p[0]);

        read(p2c[0], buffer, sizeof(buffer));
        close(p2c[0]);

        sscanf(buffer, "%d %d", &a, &b);
        result = a + b;

        sprintf(msg, "%d", result);
        write(c2p[1], msg, strlen(msg) + 1);
        close(c2p[1]);
    }

    return 0;
}
```

---

## Problem 5 — Parallel Sum

`Solutions/prob5.c` · pthread, mutex

```c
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
```

---

## Problem 6 — Ticket Counter

`Solutions/prob6.c` · pthread, mutex, race condition fix

```c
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
```

---

## Problem 7 — Hospital Bed Monitor

`Solutions/prob7.c` · semaphore, pthread, mutex

```c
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
```

---

## Problem 8 — Log Aggregator

`Solutions/prob8.c` · fork, three pipes, multiple children

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int p[3][2];
    int value[3];
    int result[3];
    int i;
    int rc;

    for (i = 0; i < 3; i++) {
        pipe(p[i]);
    }

    for (i = 0; i < 3; i++) {
        scanf("%d", &value[i]);
    }

    for (i = 0; i < 3; i++) {
        rc = fork();

        if (rc == 0) {
            close(p[i][0]);
            write(p[i][1], &value[i], sizeof(int));
            close(p[i][1]);
            return 0;
        }
    }

    for (i = 0; i < 3; i++) {
        wait(NULL);
    }

    for (i = 0; i < 3; i++) {
        close(p[i][1]);
    }

    for (i = 0; i < 3; i++) {
        read(p[i][0], &result[i], sizeof(int));
        close(p[i][0]);
    }

    printf("[Aggregator] System Health Report\n");
    printf("CPU Usage: %d%%\n", result[0]);
    printf("Memory Usage: %d%%\n", result[1]);
    printf("Disk Usage: %d%%\n", result[2]);

    return 0;
}
```

---

## Problem 9 — The Bakery

`Solutions/prob9.c` · producer-consumer, semaphores, mutex

```c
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
```

---

## Problem 10 — Pipeline Relay

`Solutions/prob10.c` · fork, pipe chain

```c
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int pipe1[2], pipe2[2];
    int rc, rc2;

    pipe(pipe1);
    pipe(pipe2);

    rc = fork();

    if (rc > 0) {
        char buffer[512];
        char *sep;

        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[1]);

        buffer[0] = '\0';
        read(pipe2[0], buffer, sizeof(buffer));
        close(pipe2[0]);
        wait(NULL);

        sep = strrchr(buffer, '|');
        if (sep != NULL) {
            *sep = '\0';
            printf("[Pipeline] Uppercase: %s | Vowels: %s\n", buffer, sep + 1);
        }
    }
    else if (rc == 0) {
        rc2 = fork();

        if (rc2 == 0) {
            char buffer[256];
            int i;

            close(pipe1[0]);
            close(pipe2[0]);
            close(pipe2[1]);

            if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
                buffer[0] = '\0';
            }
            buffer[strcspn(buffer, "\r\n")] = '\0';

            for (i = 0; buffer[i] != '\0'; i++) {
                buffer[i] = toupper((unsigned char)buffer[i]);
            }

            write(pipe1[1], buffer, strlen(buffer) + 1);
            close(pipe1[1]);
            return 0;
        }
        else {
            char buffer[256];
            char msg[512];
            int count = 0;
            int i;

            close(pipe1[1]);
            close(pipe2[0]);

            buffer[0] = '\0';
            read(pipe1[0], buffer, sizeof(buffer));
            close(pipe1[0]);
            wait(NULL);

            for (i = 0; buffer[i] != '\0'; i++) {
                if (buffer[i] == 'A' || buffer[i] == 'E' || buffer[i] == 'I' ||
                    buffer[i] == 'O' || buffer[i] == 'U') {
                    count++;
                }
            }

            sprintf(msg, "%s|%d", buffer, count);
            write(pipe2[1], msg, strlen(msg) + 1);
            close(pipe2[1]);
        }
    }

    return 0;
}
```

---

## A — Smart Parking

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

int main()
{
    int N;
    scanf("%d", &N);

    int vehicle_id[N];
    int hours[N];

    for (int i = 0; i < N; i++) {
        scanf("%d %d", &vehicle_id[i], &hours[i]);
    }

    int pipes[N][2];
    for (int i = 0; i < N; i++) {
        pipe(pipes[i]);
    }

    for (int i = 0; i < N; i++) {
        pid_t pid = fork();

        if (pid == 0) {
            for (int j = 0; j < N; j++) {
                close(pipes[j][0]);

                if (j != i) {
                    close(pipes[j][1]);
                }
            }

            int fee = hours[i] * 50;
            char report[200];

            sprintf(report,
                    "Gate %d | Vehicle %d | Fee %d",
                    i + 1, vehicle_id[i], fee);
            write(pipes[i][1], report, strlen(report) + 1);
            close(pipes[i][1]);

            exit(0);
        }
    }

    int total = 0;

    for (int i = 0; i < N; i++) {
        close(pipes[i][1]);
    }

    for (int i = 0; i < N; i++) {
        char report[200] = {0};
        read(pipes[i][0], report, sizeof(report));
        close(pipes[i][0]);

        int gate, vehicle, fee;
        sscanf(report,
               "Gate %d | Vehicle %d | Fee %d",
               &gate, &vehicle, &fee);
        printf("%s\n", report);

        total += fee;
    }

    for (int i = 0; i < N; i++) {
        wait(NULL);
    }

    printf("[Controller] Total Collection: %d\n", total);

    return 0;
}
```

---

## B — Food Delivery

```c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>

int W, R, S, O;
int shelf = 0;
int produced = 0;
int delivered = 0;
int total_orders;

sem_t empty, filled;
pthread_mutex_t mutex;

void *worker(void *arg)
{
    int id = *(int *)arg;

    for (int i = 0; i < O; i++) {
        sem_wait(&empty);

        pthread_mutex_lock(&mutex);
        shelf++;
        produced++;
        printf("[Worker %d] Prepared Order #%d | Shelf: %d/%d\n",
               id, produced, shelf, S);
        pthread_mutex_unlock(&mutex);

        sem_post(&filled);
    }

    return NULL;
}

void *rider(void *arg)
{
    int id = *(int *)arg;

    while (1) {
        sem_wait(&filled);

        pthread_mutex_lock(&mutex);

        if (delivered >= total_orders) {
            pthread_mutex_unlock(&mutex);
            return NULL;
        }

        shelf--;
        delivered++;
        printf("[Rider %d] Delivered an order | Shelf: %d/%d\n",
               id, shelf, S);
        pthread_mutex_unlock(&mutex);

        sem_post(&empty);
    }

    return NULL;
}

int main()
{
    scanf("%d %d %d %d", &W, &R, &S, &O);
    total_orders = W * O;

    sem_init(&empty, 0, S);
    sem_init(&filled, 0, 0);
    pthread_mutex_init(&mutex, NULL);

    pthread_t workers[W], riders[R];
    int worker_ids[W], rider_ids[R];

    for (int i = 0; i < R; i++) {
        rider_ids[i] = i + 1;
        pthread_create(&riders[i], NULL, rider, &rider_ids[i]);
    }

    for (int i = 0; i < W; i++) {
        worker_ids[i] = i + 1;
        pthread_create(&workers[i], NULL, worker, &worker_ids[i]);
    }

    for (int i = 0; i < W; i++) {
        pthread_join(workers[i], NULL);
    }

    for (int i = 0; i < R; i++) {
        sem_post(&filled);
    }

    for (int i = 0; i < R; i++) {
        pthread_join(riders[i], NULL);
    }

    printf("[Platform] All orders delivered successfully.\n");

    sem_destroy(&empty);
    sem_destroy(&filled);
    pthread_mutex_destroy(&mutex);

    return 0;
}
```

---

## C — String Pipe

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>

int main()
{
    int pipe1[2], pipe2[2];
    pipe(pipe1);
    pipe(pipe2);

    pid_t child = fork();

    if (child == 0) {
        pid_t grandchild = fork();

        if (grandchild == 0) {
            close(pipe1[0]);
            close(pipe1[1]);
            close(pipe2[1]);

            char str[200] = {0};
            read(pipe2[0], str, sizeof(str));
            close(pipe2[0]);

            int count = strlen(str);
            printf("[Compressor] Result: %s | Characters: %d\n",
                   str, count);
            exit(0);
        }
        else if (grandchild > 0) {
            close(pipe1[1]);
            close(pipe2[0]);

            char str[200] = {0};
            char compressed[200] = {0};
            read(pipe1[0], str, sizeof(str));
            close(pipe1[0]);

            int j = 0;
            for (int i = 0; str[i] != '\0'; i++) {
                if (str[i] != ' ') {
                    compressed[j] = str[i];
                    j++;
                }
            }
            compressed[j] = '\0';

            write(pipe2[1], compressed,
                  strlen(compressed) + 1);
            close(pipe2[1]);

            waitpid(grandchild, NULL, 0);
            exit(0);
        }
        else {
            perror("fork failed");
            exit(1);
        }
    }
    else if (child > 0) {
        close(pipe1[0]);
        close(pipe2[0]);
        close(pipe2[1]);

        char str[200];
        printf("Enter a sentence: ");
        fflush(stdout);
        fgets(str, sizeof(str), stdin);
        str[strcspn(str, "\n")] = '\0';

        write(pipe1[1], str, strlen(str) + 1);
        close(pipe1[1]);

        waitpid(child, NULL, 0);
    }
    else {
        perror("fork failed");
        return 1;
    }

    return 0;
}
```

---
