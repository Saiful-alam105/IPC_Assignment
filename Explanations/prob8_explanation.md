# Problem 8 — Log Aggregator

Code: [`prob8.c`](../Solutions/prob8.c)

## 1. What the program does

Three child processes report three system measurements:

- Child 0: CPU usage
- Child 1: Memory usage
- Child 2: Disk usage

Each child sends its integer through its own pipe. The parent reads all three values and prints one combined report.

Input:

```text
72
45
89
```

Output:

```text
[Aggregator] System Health Report
CPU Usage: 72%
Memory Usage: 45%
Disk Usage: 89%
```

## 2. Main concepts

- Multiple pipes: one dedicated pipe per child.
- `fork()` in a loop creates three children.
- Each child writes one integer to its pipe.
- The parent reads the pipes in a fixed index order, so the report lines stay correctly labelled even if children finish in a different order.

## 3. Data structures

```c
int p[3][2];
int value[3];
int result[3];
```

`p` is a 2D array of three pipes:

| Index | Pipe | Meaning |
|---:|---|---|
| `p[0]` | `p[0][0]` read, `p[0][1]` write | CPU pipe |
| `p[1]` | `p[1][0]` read, `p[1][1]` write | Memory pipe |
| `p[2]` | `p[2][0]` read, `p[2][1]` write | Disk pipe |

`value[i]` is the integer that child `i` will send.

`result[i]` is the integer the parent receives from pipe `i`.

## 4. Step-by-step flow

### Step 1: Create all three pipes before forking

```c
for (i = 0; i < 3; i++) {
    pipe(p[i]);
}
```

Creating the pipes before `fork()` means every child inherits copies of the pipe file descriptors.

### Step 2: Read the three input values

```c
for (i = 0; i < 3; i++) {
    scanf("%d", &value[i]);
}
```

The parent reads the three values first:

```text
value[0] = CPU value
value[1] = Memory value
value[2] = Disk value
```

This avoids a shared-stdin problem. After `fork()`, children share the same underlying stdin stream. If three children called `scanf()` at the same time, their reads could race, and one child's buffered input could consume bytes meant for another child. Reading the values in the parent first, then letting each child send its indexed value through its pipe, keeps the result reliable when input comes from a file or pipe.

After forking, each child has its own copy of the whole `value` array, but child `i` sends only `value[i]`.

### Step 3: Fork one child per pipe

```c
for (i = 0; i < 3; i++) {
    rc = fork();

    if (rc == 0) {
        close(p[i][0]);
        write(p[i][1], &value[i], sizeof(int));
        close(p[i][1]);
        return 0;
    }
}
```

For each iteration:

- The parent continues the loop and creates the next child.
- The child closes the read end of **its own** pipe.
- The child writes one `int` to the write end of its own pipe.
- The child closes its write end.
- The child immediately returns/exits. It must not continue the fork loop.

Sending a raw `int` with `write(..., sizeof(int))` and receiving it with the same size in `read()` is the same basic style as the class pipe-integer example.

### Step 4: Parent waits for all children

```c
for (i = 0; i < 3; i++) {
    wait(NULL);
}
```

The parent waits three times, once per child.

### Step 5: Parent closes all write ends

```c
for (i = 0; i < 3; i++) {
    close(p[i][1]);
}
```

Closing the parent's write-end copies is the correct pipe cleanup before reading. The read ends can now receive the buffered integers and then see a clean end of pipe data when appropriate.

### Step 6: Parent reads each pipe in index order

```c
for (i = 0; i < 3; i++) {
    read(p[i][0], &result[i], sizeof(int));
    close(p[i][0]);
}
```

Because each measurement has a dedicated pipe, the parent does not depend on child finish order:

```text
result[0] always comes from p[0] -> CPU
result[1] always comes from p[1] -> Memory
result[2] always comes from p[2] -> Disk
```

### Step 7: Print the report

```c
printf("[Aggregator] System Health Report\n");
printf("CPU Usage: %d%%\n", result[0]);
printf("Memory Usage: %d%%\n", result[1]);
printf("Disk Usage: %d%%\n", result[2]);
```

`%%` prints one literal percent sign.

## 5. Sample trace

Input values are stored as:

```text
value[0] = 72
value[1] = 45
value[2] = 89
```

| Process | Action |
|---|---|
| Child 0 | Writes `72` to `p[0]` |
| Child 1 | Writes `45` to `p[1]` |
| Child 2 | Writes `89` to `p[2]` |
| Parent | Waits for all three children |
| Parent | Closes all write ends |
| Parent | Reads `72`, `45`, `89` into `result[0..2]` |
| Parent | Prints CPU/Memory/Disk report |

Even if Child 2 finishes before Child 0, its value remains in `p[2]` until the parent reads that pipe. Dedicated pipes preserve the labels.

## 6. Why not one shared pipe?

If all children wrote to one pipe, the parent would receive values in arrival order. It would not reliably know which value was CPU, memory, or disk unless extra labels were added. Three pipes make the mapping part of the structure: pipe number equals metric number.

## 7. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob8 prob8.c -pthread
./prob8
```

Then enter:

```text
72
45
89
```

## 8. Common mistakes

- **Using one pipe for all children without labels:** the parent cannot reliably assign values to CPU/Memory/Disk.
- **Child continuing the fork loop:** missing `return 0` creates extra descendant processes.
- **Not closing write ends:** pipe readers may not get proper end-of-file behaviour.
- **Reading/writing different sizes:** both sides here use `sizeof(int)`.
- **All children reading stdin simultaneously:** shared stdin reads can race; see Step 2 above.

## 9. Remember

- `p[3][2]` means three separate pipes.
- Pipe index `0/1/2` maps directly to CPU/Memory/Disk.
- Each child writes only its own indexed value and exits immediately.
- The parent reads pipes in index order, so report labels are always correct.
