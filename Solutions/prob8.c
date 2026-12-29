#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int p[3][2];
    int value[3];
    int result[3];
    int i;
    int rc;

    for (i = 0; i < 3; i++) {
        pipe(p[i]);
    }

    for (i = 0; i < 3; i++) {
        scanf("%d", &value[i]);
    }

    for (i = 0; i < 3; i++) {
        rc = fork();

        if (rc == 0) {
            close(p[i][0]);
            write(p[i][1], &value[i], sizeof(int));
            close(p[i][1]);
            return 0;
        }
    }

    for (i = 0; i < 3; i++) {
        wait(NULL);
    }

    for (i = 0; i < 3; i++) {
        close(p[i][1]);
    }

    for (i = 0; i < 3; i++) {
        read(p[i][0], &result[i], sizeof(int));
        close(p[i][0]);
    }

    printf("[Aggregator] System Health Report\n");
    printf("CPU Usage: %d%%\n", result[0]);
    printf("Memory Usage: %d%%\n", result[1]);
    printf("Disk Usage: %d%%\n", result[2]);

    return 0;
}
