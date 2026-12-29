# Problem 9 — The Bakery

Code: [`prob9.c`](../Solutions/prob9.c)

## 1. What the program does

This is a bounded-buffer producer–consumer problem:

- **Bakers** are producers. Each baker bakes exactly `N` loaves.
- **Customers** are consumers. They take loaves from a shelf.
- The shelf can hold at most `S` loaves.
- Bakers must wait when the shelf is full.
- Customers must wait when the shelf is empty.
- The program ends only after all `P * N` loaves have been baked and taken.

Input:

```text
2 3 4 2
```

The meaning is:

| Variable | Value | Meaning |
|---|---:|---|
| `P` | 2 | Number of bakers |
| `C` | 3 | Number of customers |
| `S` | 4 | Shelf capacity |
| `N` | 2 | Loaves per baker |

Total loaves = `P * N = 4`.

One possible output:

```text
[Baker 1] Baked loaf #1. Shelf: 1/4
[Baker 2] Baked loaf #2. Shelf: 2/4
[Customer 1] Took a loaf. Shelf: 1/4
[Baker 1] Baked loaf #3. Shelf: 2/4
[Customer 2] Took a loaf. Shelf: 1/4
[Baker 2] Baked loaf #4. Shelf: 2/4
[Customer 3] Took a loaf. Shelf: 1/4
[Customer 1] Took a loaf. Shelf: 0/4
[Bakery] Done. Total loaves baked: 4
```

## 2. Main concepts

- Producer–consumer synchronization.
- Semaphore `empty`, initialized to shelf capacity `S`.
- Semaphore `filled`, initialized to `0`.
- Mutex `lock` protecting the shelf counters and making each printed shelf count consistent.
- A termination method so customer threads do not wait forever after the last loaf is taken.

## 3. Shared data

```c
int shelf = 0;
int shelf_size = 0;
int loaves_per_baker = 0;
int baked = 0;
int consumed = 0;
int shop_closed = 0;

sem_t empty, filled;
pthread_mutex_t lock;
```

| Variable | Purpose |
|---|---|
| `shelf` | Current number of loaves on the shelf |
| `shelf_size` | Capacity `S`, used in initialization and printing |
| `loaves_per_baker` | `N`, copied from main input for baker threads |
| `baked` | Cumulative loaves baked; used for `#L` numbering and final total |
| `consumed` | Cumulative loaves taken by customers |
| `shop_closed` | Set to `1` after all bakers finish, to wake/exit customers cleanly |
| `empty` | Semaphore counting free shelf spaces, initially `S` |
| `filled` | Semaphore counting available loaves, initially `0` |

Because every loaf is identical for this problem, the shelf only needs a counter. There is no need to store different loaf values in an array.

## 4. Baker thread: producer flow

```c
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
```

For each of its `N` loaves, a baker:

1. Calls `sem_wait(&empty)`.
   - If the shelf has space, this succeeds.
   - If the shelf is full, the baker blocks.
2. Locks the mutex.
3. Increases `shelf` and `baked`.
4. Prints the loaf number and new shelf count.
5. Unlocks the mutex.
6. Calls `sem_post(&filled)` to tell customers that one more loaf is available.

The baker thread does **not** hold the mutex while waiting on `empty`. Waiting happens before locking, which is the correct producer–consumer order.

## 5. Customer thread: consumer flow

```c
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
```

For each loaf, a customer:

1. Calls `sem_wait(&filled)`.
   - If a loaf is available, this succeeds.
   - If the shelf is empty, the customer blocks.
2. Locks the mutex.
3. Checks whether the bakery is closed **and** the shelf is empty.
   - If yes, there is no real loaf to take; the customer unlocks and exits.
   - If no, the customer takes a loaf:
     - `shelf--`
     - `consumed++`
     - Print the new shelf count.
4. Unlocks the mutex.
5. Calls `sem_post(&empty)` to tell bakers that one shelf space is free.

## 6. Why `baked` is used for `#L`

The sample numbers loaves globally:

```text
[Baker 1] Baked loaf #1
[Baker 2] Baked loaf #2
[Baker 1] Baked loaf #3
[Baker 2] Baked loaf #4
```

If the code printed the baker's local loop index `i + 1`, both bakers would print `#1` and `#2`, repeating numbers.

Instead, `baked` is a shared cumulative counter incremented under the mutex. Each loaf gets a unique global number.

## 7. Main thread flow

```c
scanf("%d %d %d %d", &P, &C, &S, &N);

shelf_size = S;
loaves_per_baker = N;

sem_init(&empty, 0, S);
sem_init(&filled, 0, 0);
pthread_mutex_init(&lock, NULL);
```

Main creates customer threads and baker threads. The creation order does not have to be perfect because semaphores make threads wait safely:

- A baker created early can bake until the shelf fills, then wait on `empty`.
- A customer created early can wait on `filled` until the first loaf appears.

Main first joins the bakers:

```c
for (i = 0; i < P; i++) {
    pthread_join(baker_thread[i], NULL);
}
```

When this loop finishes, all `P * N` loaves have been baked. No more real loaves will ever be added.

## 8. The termination problem — and the solution used here

This is the trickiest part of Problem 9.

Suppose all loaves have been taken, but some customer threads are still blocked in:

```c
sem_wait(&filled);
```

Those customers are asleep inside the semaphore call. Simply checking `consumed == P * N` at the top of a loop is not enough, because a customer already blocked in `sem_wait(&filled)` cannot return to the loop check unless somebody posts `filled` again.

If nobody posts `filled` after the last real loaf, those customers wait forever. That is a deadlock at shutdown.

### Solution in this code

After all bakers join, main does:

```c
pthread_mutex_lock(&lock);
shop_closed = 1;
pthread_mutex_unlock(&lock);

for (i = 0; i < C; i++) {
    sem_post(&filled);
}
```

Main posts `filled` exactly `C` times — one wake-up token for each customer thread.

How customers use those wake-up tokens:

- If a customer receives a wake-up when `shelf > 0`, it takes a real loaf normally. The shelf decreases and it posts `empty`.
- Eventually the shelf reaches `0`.
- A customer that then acquires `filled`, locks the mutex, sees `shop_closed == 1 && shelf == 0`, unlocks, and breaks out of its loop.
- The remaining wake-up posts allow the remaining waiting customers to reach that same exit check.

At the point where `shop_closed == 1` and `shelf == 0`, all baked loaves have been consumed. In counter terms:

```text
baked == P * N
shelf == baked - consumed == 0
therefore consumed == P * N
```

So the `shop_closed && shelf == 0` exit condition is the safe shutdown version of “stop when all loaves are gone.”

After that, main joins all customers and prints:

```text
[Bakery] Done. Total loaves baked: 4
```

## 9. Why the shelf count printed is always consistent

Both bakers and customers update `shelf` and print the new value while holding the same mutex. Therefore prints cannot show stale or duplicated shelf counts from two threads changing the shelf at the same instant.

The semaphore decides **whether** a thread may proceed. The mutex protects **the counters and printout** after permission is granted.

Correct order:

```text
sem_wait first -> lock mutex -> update/print -> unlock -> sem_post
```

## 10. Sample trace idea

One possible sequence for `2 3 4 2`:

| Event | Shelf |
|---|---:|
| Baker 1 bakes `#1` | 1/4 |
| Baker 2 bakes `#2` | 2/4 |
| Customer 1 takes one | 1/4 |
| Baker 1 bakes `#3` | 2/4 |
| Customer 2 takes one | 1/4 |
| Baker 2 bakes `#4` | 2/4 |
| Customer 3 takes one | 1/4 |
| Customer 1 takes one | 0/4 |
| Main closes shop and wakes customers | — |
| Customers exit; main prints done | 0/4 |

Exact interleaving varies, but these invariants always hold:

- Shelf count stays between `0` and `S`.
- Baker loaf numbers are `1` through `P * N`, each once.
- Customers take exactly `P * N` loaves.
- Program terminates cleanly.

## 11. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob9 prob9.c -pthread
./prob9
```

Then enter:

```text
2 3 4 2
```

## 12. Common mistakes

- **Waiting on a semaphore while holding the mutex:** other threads may be blocked from making progress; this can deadlock.
- **Initializing `empty` to `0` and `filled` to `S`:** that reverses the meanings.
- **Printing shelf outside the mutex:** another thread can change `shelf` before the print, giving wrong/duplicated counts.
- **Using the baker's loop index for `#L`:** loaf numbers repeat across bakers.
- **No termination wake-ups for customers:** the first bakers and customers work, but the program hangs after the last loaf.
- **Joining customers before bakers without a shutdown signal:** customers may wait forever for loaves that will never arrive because main is blocked joining them instead of closing the shop.

## 13. Remember

- `empty = S`: free spaces available for bakers.
- `filled = 0`: loaves available for customers.
- Semaphore wait comes before mutex lock.
- `baked` gives unique global loaf numbers.
- After bakers finish, set `shop_closed` and post `filled` once per customer so every customer can exit cleanly.
