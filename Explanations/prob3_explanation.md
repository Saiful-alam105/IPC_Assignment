# Problem 3 — Temperature Reporter

Code: [`prob3.c`](../Solutions/prob3.c)

## 1. What the program does

There are two processes:

- The **child** acts like the temperature sensor. It reads a temperature and sends it through a pipe.
- The **parent** acts like the display. It receives the temperature from the pipe and prints it.

Input:

```text
37
```

Output:

```text
[Display] Current temperature: 37°C
```

## 2. Main concepts

- A **pipe** is a one-way IPC channel between processes.
- `pipe(p)` creates a pipe with two ends:
  - `p[0]` — read end
  - `p[1]` — write end
- After `fork()`, both parent and child inherit copies of both ends.
- Each process must close the end it does not use.

## 3. Pipe diagram

```text
Child (sensor)                     Parent (display)
--------------                     ----------------
scanf temperature
write(p[1], ...)  -- pipe line --> read(p[0], ...)
close(p[1])                        close(p[0])
                                   print temperature
```

## 4. Step-by-step flow

### Step 1: Create the pipe before `fork()`

```c
int p[2];
pipe(p);

rc = fork();
```

The pipe must be created **before** `fork()`. After forking, both processes inherit the pipe file descriptors, so they can communicate through the same pipe.

If the pipe were created after `fork()`, the other process would not automatically have that pipe.

### Step 2: Child sends the temperature

```c
else if (rc == 0) {
    close(p[0]);
    scanf("%d", &temp);
    write(p[1], &temp, sizeof(int));
    close(p[1]);
}
```

Line by line:

1. `close(p[0])` — the child only writes, so it closes the read end.
2. `scanf("%d", &temp)` — read the simulated sensor value.
3. `write(p[1], &temp, sizeof(int))` — send the integer bytes into the pipe.
4. `close(p[1])` — close the write end after sending.

### Step 3: Parent receives the temperature

```c
if (rc > 0) {
    close(p[1]);
    read(p[0], &temp, sizeof(int));
    close(p[0]);
    wait(NULL);
    printf("[Display] Current temperature: %d°C\n", temp);
}
```

Line by line:

1. `close(p[1])` — the parent only reads, so it closes its write end.
2. `read(p[0], &temp, sizeof(int))` — this blocks until the child writes data.
3. `close(p[0])` — reading is finished.
4. `wait(NULL)` — collect the finished child.
5. `printf(...)` — display the received temperature.

## 5. Why the parent's `read()` waits correctly

`read()` on a pipe blocks when no data is available. So the parent does not need to guess when the child is ready.

```text
Parent calls read() -> blocks
Child writes value  -> parent's read() returns with that value
```

The parent's own `temp` variable was `0` before the pipe data arrived. The value `37` exists in the child's memory after `scanf()`, but parent and child have separate memory. The only way the parent receives `37` is through the bytes sent with `write()` and received with `read()`.

## 6. Why unused ends are closed

Each process closes the end it does not use:

| Process | Closes | Uses |
|---|---|---|
| Child | `p[0]` (read) | `p[1]` (write) |
| Parent | `p[1]` (write) | `p[0]` (read) |

This is important because a pipe reader normally sees end-of-file only when **all** write ends are closed. Leaving unused ends open is a common cause of hangs in pipe programs.

## 7. Sample trace for input `37`

| Step | Child (sensor) | Parent (display) |
|---|---|---|
| 1 | Fork happens | Fork happens |
| 2 | Closes `p[0]`, reads `37` | Closes `p[1]`, blocks in `read()` |
| 3 | Writes integer `37` to `p[1]` | — |
| 4 | Closes `p[1]` and exits | `read()` returns with `37` |
| 5 | — | Waits, then prints the display line |

## 8. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob3 prob3.c -pthread
./prob3
```

Then enter:

```text
37
```

## 9. Common mistakes

- **Creating the pipe after `fork()`:** the other process never gets the pipe.
- **Not closing unused ends:** reads can behave incorrectly or block forever.
- **Writing/reading different sizes:** here both sides use `sizeof(int)`, so they match.
- **Parent reading from stdin itself:** that defeats the purpose — the sensor child must send the value through the pipe.

## 10. Remember

- `p[0]` is the read end and `p[1]` is the write end.
- Create the pipe before `fork()` so both processes inherit it.
- Close the end you do not use.
- `read()` blocks until data arrives, which synchronizes parent and child naturally.
