#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define TEST_SIZE (100ULL * 1024ULL * 1024ULL)
#define CHUNK_SIZE (64ULL * 1024ULL)

static double now_seconds(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC_RAW, &ts) != 0) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }

    return (double)ts.tv_sec +
           (double)ts.tv_nsec / 1000000000.0;
}

static void write_all(int fd, const void *buffer, size_t count)
{
    const char *ptr = buffer;

    while (count > 0) {
        ssize_t n = write(fd, ptr, count);

        if (n < 0) {
            if (errno == EINTR)
                continue;

            perror("write");
            exit(EXIT_FAILURE);
        }

        ptr += n;
        count -= (size_t)n;
    }
}

static void read_all(int fd, void *buffer, size_t count)
{
    char *ptr = buffer;

    while (count > 0) {
        ssize_t n = read(fd, ptr, count);

        if (n < 0) {
            if (errno == EINTR)
                continue;

            perror("read");
            exit(EXIT_FAILURE);
        }

        if (n == 0) {
            fprintf(stderr, "Unexpected EOF\n");
            exit(EXIT_FAILURE);
        }

        ptr += n;
        count -= (size_t)n;
    }
}

int main(void)
{
    int pipefd[2];

    if (pipe(pipefd) != 0) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    char *buffer = malloc(CHUNK_SIZE);

    if (!buffer) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    for (size_t i = 0; i < CHUNK_SIZE; i++)
        buffer[i] = (char)(i & 0xff);

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        free(buffer);
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        /* Child: reader */
        close(pipefd[1]);

        uint64_t total_read = 0;
        char *read_buffer = malloc(CHUNK_SIZE);

        if (!read_buffer) {
            perror("malloc");
            _exit(EXIT_FAILURE);
        }

        uint64_t checksum = 0;

        while (total_read < TEST_SIZE) {
            size_t remaining = TEST_SIZE - total_read;
            size_t amount = remaining < CHUNK_SIZE
                                ? remaining
                                : CHUNK_SIZE;

            read_all(pipefd[0], read_buffer, amount);

            for (size_t i = 0; i < amount; i++)
                checksum += (unsigned char)read_buffer[i];

            total_read += amount;
        }

        printf("Reader checksum: %" PRIu64 "\n", checksum);

        free(read_buffer);
        close(pipefd[0]);
        _exit(EXIT_SUCCESS);
    }

    /* Parent: writer */
    close(pipefd[0]);

    double start = now_seconds();

    uint64_t total_written = 0;

    while (total_written < TEST_SIZE) {
        size_t remaining = TEST_SIZE - total_written;
        size_t amount = remaining < CHUNK_SIZE
                            ? remaining
                            : CHUNK_SIZE;

        write_all(pipefd[1], buffer, amount);

        total_written += amount;
    }

    close(pipefd[1]);

    int status;

    if (waitpid(pid, &status, 0) < 0) {
        perror("waitpid");
        free(buffer);
        return EXIT_FAILURE;
    }

    double end = now_seconds();

    double elapsed = end - start;
    double throughput =
        ((double)TEST_SIZE / (1024.0 * 1024.0)) /
        elapsed;

    printf("\n");
    printf("===== Fast Path IPC Baseline =====\n");
    printf("IPC mechanism : pipe()\n");
    printf("Data transferred: %.2f MiB\n",
           (double)TEST_SIZE / (1024.0 * 1024.0));
    printf("Chunk size      : %llu KiB\n",
           CHUNK_SIZE / 1024);
    printf("Elapsed time    : %.6f seconds\n", elapsed);
    printf("Throughput      : %.2f MiB/s\n", throughput);

    if (WIFEXITED(status) &&
        WEXITSTATUS(status) == EXIT_SUCCESS) {
        printf("Correctness     : PASS\n");
    } else {
        printf("Correctness     : FAIL\n");
    }

    free(buffer);

    return EXIT_SUCCESS;
}
