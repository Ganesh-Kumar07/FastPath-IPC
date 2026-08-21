#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <poll.h>
#include <sys/wait.h>

int main(void)
{
    int fd[2];

    if (pipe(fd) < 0) {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        close(fd[1]);

        struct pollfd pfd = {
            .fd = fd[0],
            .events = POLLIN
        };

        int ret = poll(&pfd, 1, 5000);

        if (ret != 1 || !(pfd.revents & POLLIN)) {
            fprintf(stderr,
                    "POLL TEST: FAIL (ret=%d revents=0x%x)\n",
                    ret, pfd.revents);
            exit(2);
        }

        char c;

        if (read(fd[0], &c, 1) != 1 || c != 'F') {
            fprintf(stderr, "POLL TEST: FAIL (read)\n");
            exit(3);
        }

        printf("POLL TEST: PASS\n");
        exit(0);
    }

    close(fd[0]);

    usleep(100000);

    char c = 'F';

    if (write(fd[1], &c, 1) != 1) {
        perror("write");
        return 4;
    }

    close(fd[1]);

    int status;
    waitpid(pid, &status, 0);

    if (WIFEXITED(status) && WEXITSTATUS(status) == 0)
        return 0;

    printf("POLL TEST: FAIL\n");
    return 5;
}
