#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int n, i;
    int rc;

    scanf("%d", &n);

    for (i = 0; i < n; i++) {
        rc = fork();

        if (rc == 0) {
            printf("[Worker %d] Processing chunk %d.\n", i + 1, i + 1);
            return 0;
        }
    }

    for (i = 0; i < n; i++) {
        wait(NULL);
    }

    printf("[Manager] All chunks processed.\n");

    return 0;
}
