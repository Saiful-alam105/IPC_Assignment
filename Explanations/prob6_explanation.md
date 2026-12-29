# Problem 6 — Ticket Counter

Code: [`prob6.c`](../Solutions/prob6.c)

## 1. What the program does

Several agent threads try to sell tickets from one shared ticket count. Each sale decreases the count by one. When no tickets remain, each agent prints that no tickets are left and exits.

Input:

```text
5 3
```

Here `5` is the total number of tickets and `3` is the number of agent threads.

One possible output:

```text
[Agent 1] Sold ticket. Remaining: 4
[Agent 2] Sold ticket. Remaining: 3
[Agent 1] Sold ticket. Remaining: 2
[Agent 3] Sold ticket. Remaining: 1
[Agent 2] Sold ticket. Remaining: 0
[Agent 3] No tickets left.
[Agent 1] No tickets left.
[System] Final ticket count: 0
```

The agent order can be different on each run. The important guarantees are:

- No ticket is sold twice.
- `tickets` never becomes negative.
- The remaining count decreases correctly from `4` to `0`.
- The final count is `0`.

## 2. Main concepts

- Threads share the global `tickets` variable.
- The operation **check `tickets > 0`, then decrement** must be atomic.
- A mutex makes the check-and-decrement one protected critical section.

## 3. Shared data

```c
int tickets = 0;

pthread_mutex_t lock;
```

`main()` reads the inputs:

```c
scanf("%d %d", &t, &a);
tickets = t;
```

So `t` is only the local input value in `main()`, while `tickets` is the global shared counter used by the agent threads.

## 4. Agent thread flow

```c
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
```

Step by step:

1. Get this agent's ID from `arg`.
2. Lock the mutex.
3. Check whether a ticket is available.
4. If yes:
   - Decrement `tickets`.
   - Print the agent ID and the new remaining count.
   - Unlock.
   - Loop again and try to sell another ticket.
5. If no:
   - Print `No tickets left.`
   - Unlock.
   - `break` out of the loop and end this thread.

The agent prints `No tickets left.` only once because after entering the `else` branch it breaks out of its loop.

## 5. Why the check and decrement must be together

Suppose `tickets == 1` and there is no mutex.

| Time | Agent 1 | Agent 2 |
|---|---|---|
| 1 | Checks: `tickets > 0`, true | — |
| 2 | — | Checks: `tickets > 0`, true |
| 3 | Decrements to `0` | — |
| 4 | — | Decrements to `-1` |

Both agents think they sold the last ticket. That is overselling.

In this code, the check, decrement, and print all happen while the mutex is locked. Therefore, only one agent can perform that whole operation at a time.

## 6. Why the print is inside the lock

The Remaining value is printed while still holding the mutex. If the agent unlocked before printing, another agent could sell a ticket first, and the printed Remaining values could appear repeated or out of order.

Keeping the print inside the critical section ensures the sold messages show the sequence `4, 3, 2, 1, 0` without duplicates.

## 7. Main thread flow

```c
pthread_mutex_init(&lock, NULL);

for (i = 0; i < a; i++) {
    id[i] = i + 1;
    pthread_create(&thread[i], NULL, agent, &id[i]);
}

for (i = 0; i < a; i++) {
    pthread_join(thread[i], NULL);
}

printf("[System] Final ticket count: %d\n", tickets);
```

- `id[i] = i + 1` gives agents IDs `1` through `a`.
- Each thread receives a pointer to its own element in the `id` array.
- Main joins every agent before reading/printing the final count.
- The mutex is destroyed after all threads finish.

## 8. Sample trace for `5 3`

One possible sequence:

| Event | `tickets` after event |
|---|---:|
| Start | 5 |
| Agent 1 sells | 4 |
| Agent 2 sells | 3 |
| Agent 1 sells | 2 |
| Agent 3 sells | 1 |
| Agent 2 sells | 0 |
| Any agent checks again | 0, prints `No tickets left.` and exits |

Because agents loop until the count reaches zero, the final count is always `0` for normal positive inputs.

It is possible for one agent to sell many tickets in a row if the scheduler keeps giving it the mutex. That is allowed; the output order is not fixed. What matters is that the total number of sold messages equals the original ticket count.

## 9. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob6 prob6.c -pthread
./prob6
```

Then enter:

```text
5 3
```

## 10. Common mistakes

- **Checking `tickets` outside the lock:** two agents can both see the same last ticket.
- **Locking only around `tickets--`:** the check and decrement are still separate, so the race remains.
- **Not breaking after `No tickets left.`:** the agent would print that message forever.
- **Printing the final count before joining:** agents might still be selling tickets.

## 11. Remember

- The critical section is: check → decrement → print.
- The mutex makes that whole section atomic.
- `break` in the `else` branch ends that agent once tickets are gone.
- `pthread_join()` before the final print guarantees all sales are complete.
