# Problem 2 — Worker Farm

Code: [`prob2.c`](../Solutions/prob2.c)

## 1. What the program does

The program reads a number `N`, then creates `N` child processes. Each child represents one worker processing one chunk.

After all workers finish, the parent (manager) prints the final message.

Input:

```text
3
```

Possible output:

```text
[Worker 1] Processing chunk 1.
[Worker 3] Processing chunk 3.
[Worker 2] Processing chunk 2.
[Manager] All chunks processed.
```

The worker order can change because the operating system schedules the processes. The manager line, however, must always be last.

## 2. Main concepts

- `fork()` inside a loop creates multiple children.
- `wait(NULL)` in a loop collects all children.
- A child must exit immediately after its work using `return 0`.

## 3. Step-by-step flow

### Step 1: Read `N`

```c
scanf("%d", &n);
```

This is done before any `fork()`, so every child inherits the same value of `n`.

### Step 2: Create workers in a loop

```c
for (i = 0; i < n; i++) {
    rc = fork();

    if (rc == 0) {
        printf("[Worker %d] Processing chunk %d.\n", i + 1, i + 1);
        return 0;
    }
}
```

Important points:

- The parent does **not** enter the `if (rc == 0)` block.
- The parent goes to the next loop iteration and creates another child.
- The child prints its worker number and immediately does `return 0`.
- `return 0` from `main()` ends that child process.

The child prints `i + 1` because loop indexes start from `0`, but worker/chunk numbers in the output start from `1`.

Each child has its own copy of `i` from the moment of `fork()`. When the parent later increments `i`, it does not change the child's copy.

### Step 3: Why the child must return immediately

This is the most important line in the child:

```c
return 0;
```

Without it, the child would continue the same `for` loop and start creating more workers itself. That would create extra processes and wrong output.

So the rule is:

```text
Child: do its one job -> return/exit immediately
Parent: continue the loop -> create the next worker
```

### Step 4: Wait for all workers

```c
for (i = 0; i < n; i++) {
    wait(NULL);
}
```

The parent calls `wait()` exactly `n` times — once for each child.

Only after all `n` waits return does the parent print:

```text
[Manager] All chunks processed.
```

That is why the manager line is always last.

## 4. Sample trace for `N = 3`

| Step | What happens |
|---|---|
| 1 | Parent reads `n = 3` |
| 2 | Fork #1: child prints Worker 1 and exits; parent continues |
| 3 | Fork #2: child prints Worker 2 and exits; parent continues |
| 4 | Fork #3: child prints Worker 3 and exits; parent continues |
| 5 | Loop ends, parent calls `wait()` 3 times |
| 6 | Parent prints the manager message |

The workers may print in `1, 2, 3` order or another order, depending on scheduling.

## 5. Why no pipe is needed

The children do not send any data back to the parent. The parent only needs to know that each child has finished. Child termination plus `wait()` is enough for that.

## 6. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob2 prob2.c -pthread
./prob2
```

Then enter:

```text
3
```

## 7. Common mistakes

- **Calling `wait()` only once:** the manager might print before some workers finish.
- **Forgetting `return` in the child:** the child continues the loop and creates extra workers.
- **Printing `i` instead of `i + 1`:** workers would be numbered `0, 1, 2`.
- **Waiting inside the creation loop:** that would still work, but the workers would run one after another instead of as a farm of parallel workers.

## 8. Remember

- One `fork()` per loop iteration creates `N` children.
- `i + 1` converts the 0-based loop index to a 1-based worker number.
- The child must `return`/`exit` immediately after printing.
- `N` calls to `wait(NULL)` guarantee the manager message is printed last.
