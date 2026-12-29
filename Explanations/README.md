# IPC Assignment — Explanations

This folder contains a detailed explanation for every solution in [`../Solutions`](../Solutions).

Read the code file and its explanation side by side. Each explanation covers:

- What the problem asks
- The main IPC/concurrency concept
- A step-by-step program flow
- A code walkthrough
- A sample trace
- Why the synchronization works
- Common mistakes to avoid
- Compile/run command and things to remember

## Index

| Problem | Topic | Code | Explanation |
|---:|---|---|---|
| 1 | Boot Sequence — `fork`, `wait` | [`prob1.c`](../Solutions/prob1.c) | [`prob1_explanation.md`](prob1_explanation.md) |
| 2 | Worker Farm — `fork` loop, multiple `wait` | [`prob2.c`](../Solutions/prob2.c) | [`prob2_explanation.md`](prob2_explanation.md) |
| 3 | Temperature Reporter — one pipe, child to parent | [`prob3.c`](../Solutions/prob3.c) | [`prob3_explanation.md`](prob3_explanation.md) |
| 4 | Remote Calculator — two pipes, string messages | [`prob4.c`](../Solutions/prob4.c) | [`prob4_explanation.md`](prob4_explanation.md) |
| 5 | Parallel Sum — pthreads, mutex, partitioned array | [`prob5.c`](../Solutions/prob5.c) | [`prob5_explanation.md`](prob5_explanation.md) |
| 6 | Ticket Counter — mutex around check-and-decrement | [`prob6.c`](../Solutions/prob6.c) | [`prob6_explanation.md`](prob6_explanation.md) |
| 7 | Hospital Bed Monitor — semaphore limiting beds | [`prob7.c`](../Solutions/prob7.c) | [`prob7_explanation.md`](prob7_explanation.md) |
| 8 | Log Aggregator — three pipes, three children | [`prob8.c`](../Solutions/prob8.c) | [`prob8_explanation.md`](prob8_explanation.md) |
| 9 | The Bakery — producer–consumer with semaphores | [`prob9.c`](../Solutions/prob9.c) | [`prob9_explanation.md`](prob9_explanation.md) |
| 10 | Pipeline Relay — two pipes, three-process chain | [`prob10.c`](../Solutions/prob10.c) | [`prob10_explanation.md`](prob10_explanation.md) |

## How to compile and test

Go to the solutions folder:

```bash
cd ../Solutions
```

Compile one program, for example:

```bash
gcc -o prob1 prob1.c -pthread
./prob1
```

Compile all of them:

```bash
for i in 1 2 3 4 5 6 7 8 9 10; do
  gcc -Wall -o prob$i prob$i.c -pthread
done
```

## General ideas repeated in these problems

### `fork()` processes vs. threads

- Processes created by `fork()` have separate ordinary memory. Data must be sent through pipes if the parent needs a child's result.
- Threads share global variables. Shared updates therefore need a mutex or semaphore protection.

### Pipe ends

- `pipe(p)` gives `p[0]` as the read end and `p[1]` as the write end.
- Create pipes before `fork()` so both processes inherit them.
- Close every end a process does not use.
- A `read()` on an empty pipe blocks until data arrives or all write ends are closed.

### `wait()` and `pthread_join()`

- `wait(NULL)` in a parent waits for one child process to terminate.
- `pthread_join(t, NULL)` waits for one thread to finish.
- Final summary lines are printed only after all relevant waits/joins.

### Mutex vs. semaphore

- A **mutex** protects shared data for one short critical section.
- A **semaphore** counts resources/permissions, such as free beds, empty shelf spaces, or filled shelf items.
- In producer–consumer code, the usual order is: semaphore wait first, then mutex lock, update/print, mutex unlock, semaphore post.
