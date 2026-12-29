# Problem 4 — Remote Calculator

Code: [`prob4.c`](../Solutions/prob4.c)

## 1. What the program does

The parent acts as the client and the child acts as a remote calculator worker.

1. The parent reads two integers `A` and `B`.
2. The parent sends them to the child **as a string** through a pipe.
3. The child parses the string, adds the numbers, and sends the result back **as a string** through a second pipe.
4. The parent prints the result.

Input:

```text
17 25
```

Output:

```text
[Client] Result: 17 + 25 = 42
```

## 2. Main concepts

- Two pipes are needed for two-way communication.
- Each pipe is one-way:
  - `p2c` — parent to child
  - `c2p` — child to parent
- Values are transmitted as strings using `sprintf()`, `sscanf()`, and `atoi()`.

## 3. Pipe diagram

```text
Parent (client)                              Child (worker)
---------------                              ----------------
scanf A, B
sprintf(msg, "%d %d", A, B)
write(p2c[1], msg) ------- p2c pipe -------> read(p2c[0], buffer)
                                             sscanf(buffer, "%d %d", &a, &b)
                                             result = a + b
read(c2p[0], buffer) <---- c2p pipe -------- sprintf(msg, "%d", result)
atoi(buffer)                                 write(c2p[1], msg)
print result
```

## 4. Why two pipes?

Both pipes are created before `fork()`:

```c
pipe(p2c);   // parent -> child
pipe(c2p);   // child -> parent
```

After `fork()`, both processes inherit all four file descriptors. Each process then closes the ends it does not use:

| Process | Keeps | Closes |
|---|---|---|
| Parent | `p2c[1]` write, `c2p[0]` read | `p2c[0]`, `c2p[1]` |
| Child | `p2c[0]` read, `c2p[1]` write | `p2c[1]`, `c2p[0]` |

A single pipe has one direction for normal reading/writing, so request/response communication needs two pipes.

Parent code:

```c
close(p2c[0]);
close(c2p[1]);
```

Child code:

```c
close(p2c[1]);
close(c2p[0]);
```

## 5. Step-by-step flow

### Step 1: Parent reads and formats the numbers

```c
scanf("%d %d", &a, &b);
sprintf(msg, "%d %d", a, b);
write(p2c[1], msg, strlen(msg) + 1);
close(p2c[1]);
```

For input `17 25`, `msg` becomes the string:

```text
17 25
```

The parent writes `strlen(msg) + 1` bytes. The extra `+1` includes the string's terminating `'\0'`, so the child receives a complete C string.

Closing `p2c[1]` tells the child that no more request data will arrive.

### Step 2: Child parses and calculates

```c
read(p2c[0], buffer, sizeof(buffer));
close(p2c[0]);

sscanf(buffer, "%d %d", &a, &b);
result = a + b;
```

`read()` blocks until the parent writes the string. `sscanf()` then converts the string back into two integers.

The child has its own `a` and `b` variables because after `fork()` the child does not share memory with the parent.

### Step 3: Child sends the result back as a string

```c
sprintf(msg, "%d", result);
write(c2p[1], msg, strlen(msg) + 1);
close(c2p[1]);
```

The result integer is converted to a string first. For the sample, the child sends:

```text
42
```

### Step 4: Parent reads and displays the result

```c
read(c2p[0], buffer, sizeof(buffer));
close(c2p[0]);
wait(NULL);

result = atoi(buffer);
printf("[Client] Result: %d + %d = %d\n", a, b, result);
```

- `read()` blocks until the child sends the reply.
- `atoi(buffer)` converts the result string back to an integer.
- The parent still has its original `a` and `b`, so it can print `17 + 25 = 42`.
- `wait(NULL)` collects the child after the reply has been received.

## 6. Why this does not deadlock

The communication happens in a clear request/response order:

```text
Parent writes request -> child reads request -> child writes reply -> parent reads reply
```

The messages are very small, so they fit in the pipe buffers. The parent is not trying to read a reply before sending the request, and the child is not trying to reply before reading the request.

## 7. Sample trace

| Step | Parent | Child |
|---|---|---|
| 1 | Reads `17` and `25` | Blocks in `read(p2c)` |
| 2 | Sends string `"17 25"` | — |
| 3 | Blocks in `read(c2p)` | Reads `"17 25"`, parses it |
| 4 | — | Computes `42`, sends string `"42"` |
| 5 | Reads `"42"`, converts with `atoi()` | Exits |
| 6 | Prints `[Client] Result: 17 + 25 = 42` | — |

Negative numbers also work because they are sent as text, for example `"-5 5"` is parsed back into `-5` and `5`.

## 8. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob4 prob4.c -pthread
./prob4
```

Then enter:

```text
17 25
```

## 9. Common mistakes

- **Using only one pipe for both directions:** request and reply can get mixed up.
- **Forgetting unused-end closes:** a `read()` may never see end-of-file and can hang.
- **Writing only `strlen(msg)` bytes:** the receiver may not get the terminating `'\0'` and string functions can read past the data.
- **Child reading from stdin:** the child must receive the numbers from the pipe, not from the keyboard/input file.

## 10. Remember

- `p2c` carries the request; `c2p` carries the reply.
- `sprintf()` converts integers to a string before sending.
- `sscanf()` and `atoi()` convert received strings back to integers.
- Close every end you do not use.
