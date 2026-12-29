#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    int rc = fork();

    if (rc > 0) {
        wait(NULL);
        printf("[Network] Service started.\n");
    }
    else if (rc == 0) {
        printf("[Storage] Mounting drives...\n");
        sleep(2);
        printf("[Storage] Ready.\n");
    }

    return 0;
}
