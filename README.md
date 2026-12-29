# IPC & Concurrency Assignment

My solutions for the Operating Systems lab assignment on inter-process communication (IPC), threads, and synchronization. All programs are written in **C** and use POSIX APIs such as `fork()`, pipes, pthreads, mutexes, and semaphores.

## Repository structure

```text
.
├── IPC_Assignment.pdf      # Assignment question paper
├── Solutions/              # C source files, prob1.c - prob10.c
└── Explanations/           # Detailed explanation for every problem
    ├── README.md
    └── prob1_explanation.md ... prob10_explanation.md
```

> The teacher-provided `Os Lab Process API Codes` folder is intentionally not included in this repository (see `.gitignore`).

## Problems

| # | Title | Concepts | Code | Explanation |
|---:|---|---|---|---|
| 1 | Boot Sequence | `fork`, `wait` | [prob1.c](Solutions/prob1.c) | [Explanation](Explanations/prob1_explanation.md) |
| 2 | Worker Farm | `fork` loop, multiple `wait` | [prob2.c](Solutions/prob2.c) | [Explanation](Explanations/prob2_explanation.md) |
| 3 | Temperature Reporter | `fork`, pipe | [prob3.c](Solutions/prob3.c) | [Explanation](Explanations/prob3_explanation.md) |
| 4 | Remote Calculator | `fork`, two pipes, string messages | [prob4.c](Solutions/prob4.c) | [Explanation](Explanations/prob4_explanation.md) |
| 5 | Parallel Sum | pthreads, mutex | [prob5.c](Solutions/prob5.c) | [Explanation](Explanations/prob5_explanation.md) |
| 6 | Ticket Counter | pthreads, mutex, race-condition fix | [prob6.c](Solutions/prob6.c) | [Explanation](Explanations/prob6_explanation.md) |
| 7 | Hospital Bed Monitor | semaphore, pthreads, mutex | [prob7.c](Solutions/prob7.c) | [Explanation](Explanations/prob7_explanation.md) |
| 8 | Log Aggregator | `fork`, three pipes | [prob8.c](Solutions/prob8.c) | [Explanation](Explanations/prob8_explanation.md) |
| 9 | The Bakery | producer–consumer, semaphores, mutex | [prob9.c](Solutions/prob9.c) | [Explanation](Explanations/prob9_explanation.md) |
| 10 | Pipeline Relay | `fork`, pipe chain | [prob10.c](Solutions/prob10.c) | [Explanation](Explanations/prob10_explanation.md) |

Each explanation file walks through the flow of its program step by step, explains the synchronization/pipe handling, gives a sample trace, and lists common mistakes.

## How to compile and run

These programs use POSIX APIs (`fork`, pipes, pthreads, semaphores), so compile them on Linux, macOS, or inside WSL on Windows — a native Windows compiler will not work.

From the repository root, compile a single program:

```bash
gcc -Wall -Wextra -o prob1 Solutions/prob1.c -pthread
./prob1
```

Or compile all ten programs:

```bash
for i in 1 2 3 4 5 6 7 8 9 10; do
  gcc -Wall -Wextra -o prob$i Solutions/prob$i.c -pthread
done
```

## Sample inputs

| Program | Input |
|---|---|
| prob1 | *(none)* |
| prob2 | `3` |
| prob3 | `37` |
| prob4 | `17 25` |
| prob5 | `8` followed by `10 20 30 40 50 60 70 80` |
| prob6 | `5 3` — total tickets, then number of agents |
| prob7 | `2 4` — total beds, then number of patients |
| prob8 | `72`, `45`, `89` — one value per line (CPU, Memory, Disk) |
| prob9 | `2 3 4 2` — bakers, customers, shelf size, loaves per baker |
| prob10 | `hello world` — a full line, spaces included |

Quick examples:

```bash
printf "3\n" | ./prob2
printf "17 25\n" | ./prob4
printf "hello world\n" | ./prob10
```

## Notes

- **Prob5** assumes `N` is divisible by 4 (as stated in the assignment) and `N ≤ 1000`.
- **Prob8** reads the three input values in the parent before forking, then each child sends its own value through its dedicated pipe. This avoids races when several children try to read the same stdin at once.
- **Prob9** wakes the customer threads with extra `filled` posts after the last baker finishes, so customers blocked in `sem_wait()` can exit cleanly instead of hanging.
- **Prob10** relays messages through two pipes: A sends the uppercase sentence to B, and B forwards `UPPERCASE|COUNT` to C so the final process can print the full report.

## Topics covered

- Process creation and waiting: `fork()`, `wait()`
- IPC with pipes: one-way pipes, two-way pipe pairs, multiple pipes, closing unused ends
- Threads: `pthread_create()`, `pthread_join()`
- Synchronization: mutexes for shared counters, semaphores for resource limits and producer–consumer bounds
