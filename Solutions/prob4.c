#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int p2c[2], c2p[2];
    int a = 0, b = 0, result = 0;
    char msg[100];
    char buffer[100];
    int rc;

    pipe(p2c);
    pipe(c2p);

    rc = fork();

    if (rc > 0) {
        close(p2c[0]);
        close(c2p[1]);

        scanf("%d %d", &a, &b);
        sprintf(msg, "%d %d", a, b);
        write(p2c[1], msg, strlen(msg) + 1);
        close(p2c[1]);

        read(c2p[0], buffer, sizeof(buffer));
        close(c2p[0]);
        wait(NULL);

        result = atoi(buffer);
        printf("[Client] Result: %d + %d = %d\n", a, b, result);
    }
    else if (rc == 0) {
        close(p2c[1]);
        close(c2p[0]);

        read(p2c[0], buffer, sizeof(buffer));
        close(p2c[0]);

        sscanf(buffer, "%d %d", &a, &b);
        result = a + b;

        sprintf(msg, "%d", result);
        write(c2p[1], msg, strlen(msg) + 1);
        close(c2p[1]);
    }

    return 0;
}
