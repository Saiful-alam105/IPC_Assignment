#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int p[2];
    int temp = 0;
    int rc;

    pipe(p);

    rc = fork();

    if (rc > 0) {
        close(p[1]);
        read(p[0], &temp, sizeof(int));
        close(p[0]);
        wait(NULL);
        printf("[Display] Current temperature: %d°C\n", temp);
    }
    else if (rc == 0) {
        close(p[0]);
        scanf("%d", &temp);
        write(p[1], &temp, sizeof(int));
        close(p[1]);
    }

    return 0;
}
