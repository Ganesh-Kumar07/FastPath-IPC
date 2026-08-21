#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define SIZE 4096
#define ROUNDS 10000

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

        char buf[SIZE];

        for (int i = 0; i < ROUNDS; i++) {
            ssize_t n = read(fd[0], buf, SIZE);

            if (n != SIZE) {
                fprintf(stderr, "FAIL: read %zd at round %d\n", n, i);
                exit(2);
            }

            for (int j = 0; j < SIZE; j++) {
                if (buf[j] != (char)(j & 0xff)) {
                    fprintf(stderr,
                            "FAIL: corruption at round %d offset %d\n",
                            i, j);
                    exit(3);
                }
            }
        }

        close(fd[0]);
        exit(0);
    }

    close(fd[0]);

    char buf[SIZE];

    for (int j = 0; j < SIZE; j++)
        buf[j] = (char)(j & 0xff);

    for (int i = 0; i < ROUNDS; i++) {
        ssize_t n = write(fd[1], buf, SIZE);

        if (n != SIZE) {
            fprintf(stderr, "FAIL: write %zd at round %d\n", n, i);
            return 4;
        }
    }

    close(fd[1]);

    int status;
    waitpid(pid, &status, 0);

    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        printf("PIPE REGRESSION: PASS\n");
        printf("Rounds     : %d\n", ROUNDS);
        printf("Chunk size : %d bytes\n", SIZE);
        return 0;
    }

    printf("PIPE REGRESSION: FAIL\n");
    return 5;
}
