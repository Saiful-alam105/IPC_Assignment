# Problem 7 — Hospital Bed Monitor

Code: [`prob7.c`](../Solutions/prob7.c)

## 1. What the program does

A hospital has `B` beds. Each patient is a thread.

- If a bed is free, the patient is admitted.
- The patient stays for treatment for 1 second.
- The patient is then discharged and releases the bed.
- If all beds are busy, arriving patients wait at `sem_wait()`.

Input:

```text
2 4
```

Here `B = 2` beds and `P = 4` patients.

One possible output:

```text
[Patient 1] Admitted. Beds in use: 1
[Patient 2] Admitted. Beds in use: 2
[Patient 1] Discharged.
[Patient 3] Admitted. Beds in use: 2
[Patient 2] Discharged.
[Patient 4] Admitted. Beds in use: 2
[Patient 3] Discharged.
[Patient 4] Discharged.
[Hospital] All patients treated.
```

## 2. Main concepts

- A semaphore limits how many threads can be in a section at the same time.
- `sem_init(&bed, 0, B)` creates `B` free-bed tokens.
- `sem_wait(&bed)` takes one token, or blocks if none is free.
- `sem_post(&bed)` returns one token.
- A mutex protects the displayed `beds_in_use` counter.

## 3. Shared data

```c
int beds_in_use = 0;

sem_t bed;
pthread_mutex_t lock;
```

- `bed` is the semaphore. Its initial value is the number of beds `B`.
- `beds_in_use` is only a counter for display.
- `lock` protects `beds_in_use` while it is changed and printed.

The semaphore controls admission. The mutex only protects the counter.

## 4. Patient thread flow

```c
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
```

Step by step:

1. **Acquire a bed:** `sem_wait(&bed)` decreases the semaphore. If it is already `0`, this patient blocks until another patient releases a bed.
2. **Enter admitted state:** lock the mutex, increment `beds_in_use`, print with the new count, unlock.
3. **Treatment:** `sleep(1)` happens **without** holding the mutex. Other patients can be admitted or discharged during this time.
4. **Discharge:** print the discharged message.
5. **Update display counter:** lock the mutex, decrement `beds_in_use`, unlock.
6. **Release the bed:** `sem_post(&bed)` increases the semaphore so a waiting patient can enter.

## 5. Why at most `B` patients are admitted at once

The semaphore starts with value `B`.

For `B = 2`:

```text
Initial semaphore value: 2
Patient 1 sem_wait -> 1, admitted
Patient 2 sem_wait -> 0, admitted
Patient 3 sem_wait -> blocks
Patient 4 sem_wait -> blocks
Patient 1 sem_post -> 1, one waiting patient can proceed
```

A patient can increment `beds_in_use` only after successfully acquiring a semaphore token. Since there are only `B` tokens, `beds_in_use` can never exceed `B`.

The counter is decremented before `sem_post()`. Therefore, a new patient cannot increment the counter past the limit while the old patient still has its bed token.

## 6. Why the mutex is used only briefly

The mutex is **not** held during `sleep(1)`.

That is important. Treatment time is supposed to happen in parallel for different occupied beds. Holding the mutex during sleep would block other threads from updating/printing the bed count and would make the program behave almost serially.

The mutex is needed only for the short operations:

```text
beds_in_use++ and print
beds_in_use-- 
```

## 7. Main thread flow

```c
scanf("%d %d", &B, &P);

sem_init(&bed, 0, B);
pthread_mutex_init(&lock, NULL);
```

Main then creates `P` patient threads. Each receives its own ID from the `id` array.

After creating the threads, main joins all of them:

```c
for (i = 0; i < P; i++) {
    pthread_join(thread[i], NULL);
}

printf("[Hospital] All patients treated.\n");
```

So the final hospital message appears only after every patient has been discharged.

Finally, the semaphore and mutex are destroyed.

## 8. Sample trace for `2 4`

| Event | Semaphore after | Beds in use |
|---|---:|---:|
| Start | 2 | 0 |
| Patient 1 admitted | 1 | 1 |
| Patient 2 admitted | 0 | 2 |
| Patient 3/4 try to enter | 0 | 2, they wait |
| Patient 1 discharged | 1, then a waiter takes it | decreases, then rises to 2 |
| Patient 2 discharged | 1, then a waiter takes it | decreases, then rises to 2 |
| Remaining patients discharged | 2 | 0 |

Exact admission/discharge order can vary, but the `Beds in use:` number is never greater than `2`.

## 9. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob7 prob7.c -pthread
./prob7
```

Then enter:

```text
2 4
```

## 10. Common mistakes

- **Holding the mutex during `sleep(1)`:** patients no longer overlap properly.
- **Updating `beds_in_use` without a mutex:** two patients can read/write the counter at the same time and print wrong values.
- **Calling `sem_post()` before decrementing the counter:** the displayed count could briefly exceed `B`.
- **Printing the final message before `pthread_join()`:** some patients may not have finished treatment.

## 11. Remember

- The semaphore value `B` is the real limit on admitted patients.
- `sem_wait()` acquires a bed; `sem_post()` releases it.
- The mutex protects only the `beds_in_use` counter.
- Do not hold the mutex during the 1-second treatment sleep.
