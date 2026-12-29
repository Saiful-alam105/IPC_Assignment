# Problem 5 — Parallel Sum

Code: [`prob5.c`](../Solutions/prob5.c)

## 1. What the program does

The program reads `N` integers and adds them using 4 threads. Each thread adds one quarter of the array and stores its contribution into one shared `total`. A mutex protects `total` so parallel updates do not overwrite each other.

Input:

```text
8
10 20 30 40 50 60 70 80
```

Output:

```text
[System] Total transactions: 360
```

## 2. Main concepts

- Threads in the same process share global memory.
- `pthread_create()` starts a thread.
- `pthread_join()` waits for a thread to finish.
- `pthread_mutex_t` protects the shared `total` from race conditions.
- Each thread receives its starting index through its function argument.

## 3. Global data

```c
int arr[1000];
int n;
int part;
long long total = 0;

pthread_mutex_t lock;
```

Why these are global:

- `arr` holds all input values.
- `part` is the size of each thread's portion.
- `total` must be shared by all threads.
- `lock` is used by all threads.

Threads can access global variables directly. That is different from `fork()`, where child and parent have separate copies of ordinary variables.

`total` is `long long` because the sum of up to 1000 integers can exceed a small `int` range in some tests. It is printed with `%lld`.

## 4. Dividing the array

The problem states that `N` is divisible by 4.

```c
part = n / 4;
```

For `N = 8`, `part = 2`.

| Thread | Start index | Values handled |
|---|---:|---|
| 0 | `0 * 2 = 0` | `arr[0]`, `arr[1]` → 10, 20 |
| 1 | `1 * 2 = 2` | `arr[2]`, `arr[3]` → 30, 40 |
| 2 | `2 * 2 = 4` | `arr[4]`, `arr[5]` → 50, 60 |
| 3 | `3 * 2 = 6` | `arr[6]`, `arr[7]` → 70, 80 |

In code:

```c
start[i] = i * part;
pthread_create(&t[i], NULL, worker, &start[i]);
```

Each thread is passed `&start[i]`, so it receives its own starting index.

## 5. Worker thread code

```c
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
```

Line by line:

1. `int start = *(int *)arg;` converts the `void *` argument back to an integer starting index.
2. The loop runs from `start` to `start + part - 1`, exactly one quarter of the array.
3. Before updating the shared `total`, the thread locks the mutex.
4. It adds one array element.
5. It unlocks the mutex so another thread can update `total`.

Only one thread can execute the locked update at a time. This prevents lost additions.

## 6. Main thread flow

```c
scanf("%d", &n);

for (i = 0; i < n; i++) {
    scanf("%d", &arr[i]);
}

part = n / 4;

pthread_mutex_init(&lock, NULL);
```

The input is read completely **before** the threads are created. That way, no thread starts reading `arr` while the main thread is still filling it.

Then the main thread:

1. Initializes the mutex.
2. Creates 4 worker threads.
3. Joins all 4 threads.
4. Prints `total`.
5. Destroys the mutex.

## 7. Why `pthread_join()` matters

```c
for (i = 0; i < 4; i++) {
    pthread_join(t[i], NULL);
}

printf("[System] Total transactions: %lld\n", total);
```

Worker threads run asynchronously. Without `pthread_join()`, main might print `total` before some workers have added their portions.

After all joins return, every addition is complete, so `total` has its final value.

## 8. Sample trace

```text
Thread 0 adds 10, stops at 20, unlocks after each addition
Thread 1 adds 30, 40
Thread 2 adds 50, 60
Thread 3 adds 70, 80
```

The exact interleaving can change, but the final sum is always:

```text
10 + 20 + 30 + 40 + 50 + 60 + 70 + 80 = 360
```

## 9. The race condition being prevented

Updating `total` is not one machine operation. It is roughly:

```text
read total -> add arr[i] -> write total back
```

Without a mutex, two threads could read the same old `total` value, add different numbers, and write back. One addition would be lost.

The mutex makes the check/update of `total` happen one thread at a time.

## 10. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob5 prob5.c -pthread
./prob5
```

## 11. Common mistakes

- **No mutex around `total`:** additions can be lost.
- **Passing `&i` to every thread:** all threads may receive the same final loop value because `i` is one shared variable that keeps changing. This code passes `&start[i]`, a separate array element for each thread.
- **Printing before `pthread_join()`:** the total may be incomplete.
- **Forgetting `%lld` for `long long`:** undefined/wrong printing can occur.

## 12. Remember

- Threads share globals; processes created by `fork()` do not.
- `arg` carries the thread's starting index.
- Mutex protects the shared `total` update.
- Join all threads before printing the final total.
