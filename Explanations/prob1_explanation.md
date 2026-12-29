# Problem 1 — Boot Sequence

Code: [`prob1.c`](../Solutions/prob1.c)

## 1. What the program does

The program simulates an embedded system starting two services.

1. A child process starts the storage service.
2. The child prints a mounting message, waits 2 seconds, and prints that storage is ready.
3. Only after the child finishes does the parent print that the network service has started.

No input is needed. The important part is the output order:

```text
[Storage] Mounting drives...
[Storage] Ready.
[Network] Service started.
```

## 2. Main concepts

- `fork()` creates a new child process.
- The return value of `fork()` tells the program whether it is the parent or the child.
- `wait(NULL)` in the parent blocks until the child terminates.
- `sleep(2)` pauses the child for 2 seconds.

## 3. Step-by-step flow

### Step 1: Create the child

```c
int rc = fork();
```

After `fork()`, both processes continue executing the same program, but they are now separate processes.

The return value `rc` is different in each process:

| Process | Value of `rc` | Meaning |
|---|---:|---|
| Parent | Child's PID (greater than 0) | I created a child |
| Child | 0 | I am the child process |
| Error | Less than 0 | Fork failed |

### Step 2: Parent waits

```c
if (rc > 0) {
    wait(NULL);
    printf("[Network] Service started.\n");
}
```

`wait(NULL)` does not return immediately. The parent sleeps/pauses until the child finishes.

Because of this, the parent cannot print the network message early. The network line is guaranteed to be last.

### Step 3: Child runs the storage service

```c
else if (rc == 0) {
    printf("[Storage] Mounting drives...\n");
    sleep(2);
    printf("[Storage] Ready.\n");
}
```

The child prints the first line immediately. Then `sleep(2)` pauses only the child for 2 seconds. The parent is also paused, but inside `wait(NULL)`.

After printing `[Storage] Ready.`, the child reaches the end of its branch and exits when `main()` returns. That causes the parent's `wait(NULL)` to return.

### Step 4: Parent prints the network message

Only after `wait(NULL)` returns does the parent print:

```text
[Network] Service started.
```

## 4. Sample trace

| Time | What happens |
|---|---|
| Start | Parent calls `fork()` |
| Immediately | Child prints `[Storage] Mounting drives...` |
| 0–2 seconds | Child sleeps; parent is blocked in `wait()` |
| After 2 seconds | Child prints `[Storage] Ready.` and exits |
| After child exits | Parent's `wait()` returns |
| End | Parent prints `[Network] Service started.` |

## 5. Why `wait()` is necessary

If the parent did not call `wait()`, both processes would run independently. The parent might print the network message before the storage messages, or even exit before the child finishes.

`wait(NULL)` creates the required ordering:

```text
Child finishes first -> parent continues afterwards
```

## 6. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob1 prob1.c -pthread
./prob1
```

## 7. Common mistakes

- **Printing the network message before `wait()`:** the order is no longer guaranteed.
- **Calling `sleep(2)` in the parent instead of the child:** the storage service is supposed to be the slow part.
- **Confusing `rc > 0` and `rc == 0`:** `rc == 0` is the child, not the parent.

## 8. Remember

- `fork()` returns `0` in the child and the child's PID in the parent.
- `wait(NULL)` in the parent blocks until the child terminates.
- This program uses `wait()` only for ordering — no data is sent between the processes.
