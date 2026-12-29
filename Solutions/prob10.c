#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int pipe1[2], pipe2[2];
    int rc, rc2;

    pipe(pipe1);
    pipe(pipe2);

    rc = fork();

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
    else if (rc == 0) {
        rc2 = fork();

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
    }

    return 0;
}
