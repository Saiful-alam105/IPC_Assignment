# Problem 10 — Pipeline Relay

Code: [`prob10.c`](../Solutions/prob10.c)

## 1. What the program does

Three processes form a chain:

```text
A (grandchild) -> B (child) -> C (parent/main)
```

- Process **A** reads a sentence from stdin, converts it to uppercase, and sends it through `pipe1`.
- Process **B** reads the uppercase sentence, counts vowels, and sends the result information through `pipe2`.
- Process **C** reads the final message and prints the report.

Input:

```text
hello world
```

Output:

```text
[Pipeline] Uppercase: HELLO WORLD | Vowels: 3
```

Second sample:

```text
Input:  the quick brown fox
Output: [Pipeline] Uppercase: THE QUICK BROWN FOX | Vowels: 5
```

## 2. Main concepts

- Two `fork()` calls create three processes.
- Fork order: main parent `C` forks `B`; then `B` forks `A`.
- Two pipes form a relay pipeline.
- `fgets()` reads a whole line including spaces.
- `toupper()` converts lowercase letters to uppercase.
- `wait(NULL)` collects child/grandchild processes.
- Correct closing of pipe ends controls blocking and end-of-file.

## 3. Process and pipe diagram

```text
stdin
  |
  v
+---+   pipe1    +---+   pipe2    +---+
| A | ---------> | B | ---------> | C |
+---+ uppercase  +---+ msg        +---+
 grandchild      child            parent/main
                 counts vowels    prints report
```

## 4. Creating the pipes and processes

```c
int pipe1[2], pipe2[2];

pipe(pipe1);
pipe(pipe2);

rc = fork();
```

Both pipes are created before any fork, so all processes inherit the file descriptors.

The first fork creates process `B`:

- In the original parent `C`, `rc > 0`.
- In `B`, `rc == 0`.

Inside `B`, a second fork creates process `A`:

- In `B`, `rc2 > 0`.
- In `A`, `rc2 == 0`.

So the process tree is:

```text
C (main/parent)
└── B (child)
    └── A (grandchild)
```

## 5. Process A: read, uppercase, send

```c
if (rc2 == 0) {
    char buffer[256];
    int i;

    close(pipe1[0]);
    close(pipe2[0]);
    close(pipe2[1]);

    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        buffer[0] = '\0';
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';

    for (i = 0; buffer[i] != '\0'; i++) {
        buffer[i] = toupper((unsigned char)buffer[i]);
    }

    write(pipe1[1], buffer, strlen(buffer) + 1);
    close(pipe1[1]);
    return 0;
}
```

Important details:

1. A closes `pipe1[0]` because it only writes to `pipe1`.
2. A closes both ends of `pipe2` because it does not use `pipe2` at all.
3. `fgets()` reads the **whole line**, including spaces. This matters because the sample input is `hello world`; using `scanf("%s")` would stop at the space and read only `hello`.
4. `buffer[strcspn(buffer, "\r\n")] = '\0';` removes the trailing newline (and carriage return for CRLF input).
5. The loop converts every character with `toupper()`.
6. A writes `strlen(buffer) + 1` bytes to `pipe1[1]`, including the terminating `'\0'`.
7. A closes `pipe1[1]` and returns/exits.

### Critical fork/close detail

Process `B` must **not** close `pipe1[1]` before forking `A`.

Why? A child inherits only the file descriptors that are open at the moment of `fork()`. If `B` closed `pipe1[1]` before the second fork, `A` would never inherit the write end of `pipe1` and could not send the uppercase string.

So in this code, `B` closes its own copy of `pipe1[1]` only **after** forking `A`, in the `else` branch.

## 6. Process B: count vowels and forward

```c
else {
    char buffer[256];
    char msg[512];
    int count = 0;
    int i;

    close(pipe1[1]);
    close(pipe2[0]);

    buffer[0] = '\0';
    read(pipe1[0], buffer, sizeof(buffer));
    close(pipe1[0]);
    wait(NULL);

    for (i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] == 'A' || buffer[i] == 'E' || buffer[i] == 'I' ||
            buffer[i] == 'O' || buffer[i] == 'U') {
            count++;
        }
    }

    sprintf(msg, "%s|%d", buffer, count);
    write(pipe2[1], msg, strlen(msg) + 1);
    close(pipe2[1]);
}
```

Step by step:

1. B closes `pipe1[1]` (its writer copy) and `pipe2[0]` (it only writes to `pipe2`).
2. B blocks in `read(pipe1[0], ...)` until A sends the uppercase sentence.
3. B closes `pipe1[0]`.
4. B calls `wait(NULL)` to collect its child `A`.
5. B counts only uppercase vowels `A, E, I, O, U`. Lowercase checks are not needed because A already converted the sentence to uppercase.
6. B builds one message:

```text
UPPERCASE_SENTENCE|COUNT
```

For example:

```text
HELLO WORLD|3
```

7. B writes that message to `pipe2[1]` and closes it.

### Why B forwards the uppercase sentence too

Process `C` must print both the uppercase sentence and the vowel count. If `pipe2` carried only the count, `C` would receive `3` but would have no way to know the uppercase sentence was `HELLO WORLD`.

Therefore B sends `uppercase|count` as one string. The count is still sent as a string, and the uppercase text is relayed in the same message so the final process can print the full report.

## 7. Process C: receive and print

```c
if (rc > 0) {
    char buffer[512];
    char *sep;

    close(pipe1[0]);
    close(pipe1[1]);
    close(pipe2[1]);

    buffer[0] = '\0';
    read(pipe2[0], buffer, sizeof(buffer));
    close(pipe2[0]);
    wait(NULL);

    sep = strrchr(buffer, '|');
    if (sep != NULL) {
        *sep = '\0';
        printf("[Pipeline] Uppercase: %s | Vowels: %s\n", buffer, sep + 1);
    }
}
```

Step by step:

1. C closes both ends of `pipe1` because it does not use that pipe directly.
2. C closes `pipe2[1]` because it only reads from `pipe2`.
3. `read(pipe2[0], ...)` blocks until B sends the final message.
4. C closes `pipe2[0]` and waits for its child `B`.
5. `strrchr(buffer, '|')` finds the **last** `'|'`. That is the separator added by B. Using the last one is safe even if the original sentence itself contains a `'|'` character.
6. Replacing that `'|'` with `'\0'` splits the message into two C strings:
   - `buffer` → uppercase sentence
   - `sep + 1` → vowel count as a string
7. C prints:

```text
[Pipeline] Uppercase: HELLO WORLD | Vowels: 3
```

## 8. Sample trace: `hello world`

| Step | Process | Action |
|---|---|---|
| 1 | C | Creates `pipe1`, `pipe2`; forks B |
| 2 | B | Forks A |
| 3 | A | Reads `hello world` with `fgets()` |
| 4 | A | Converts to `HELLO WORLD` |
| 5 | A | Writes `HELLO WORLD` to `pipe1`, closes, exits |
| 6 | B | Reads `HELLO WORLD` from `pipe1` |
| 7 | B | Counts vowels: `E`, `O`, `O` → `3` |
| 8 | B | Sends `HELLO WORLD|3` through `pipe2` |
| 9 | C | Reads `HELLO WORLD|3` from `pipe2` |
| 10 | C | Splits at `|`, prints the final report |

## 9. Why closing pipe ends matters here

With two pipes and three processes, almost every process inherits ends it does not need.

Examples:

- A must close `pipe2` ends so an extra inherited writer/reader does not interfere.
- B must close `pipe1[1]` after forking A so the only remaining writer copy that matters is A's.
- C must close `pipe2[1]` so B is the only process writing the final message.

Correct closes let `read()` receive data and eventually observe clean pipe endings instead of blocking because an unused write end is still open somewhere.

## 10. Buffer sizes

- A and B use `buffer[256]`, so the sentence line should fit within 255 characters.
- B's `msg[512]` and C's `buffer[512]` leave room for the sentence plus `'|'` plus the vowel count and `'\0'`.

## 11. Compile and run

From the `Solutions` folder:

```bash
gcc -o prob10 prob10.c -pthread
./prob10
```

Then enter a full line:

```text
hello world
```

## 12. Common mistakes

- **Using `scanf("%s")` in A:** it stops at the first space, so `hello world` becomes only `hello`.
- **Closing `pipe1[1]` in B before forking A:** A never inherits the write end and sends nothing.
- **Counting lowercase vowels in B:** after A's conversion there are no lowercase letters; check `A E I O U`.
- **Forgetting `wait(NULL)`:** child/grandchild processes are not collected properly.
- **Wrong fork order:** C must fork B first, then B must fork A.

## 13. Remember

- Process tree: `C -> B -> A`.
- `pipe1`: A to B uppercase sentence.
- `pipe2`: B to C message `UPPERCASE|COUNT`.
- Use `fgets()` to preserve spaces.
- B closes `pipe1[1]` only after forking A.
- C uses `strrchr()` to split at the last `'|'`.
