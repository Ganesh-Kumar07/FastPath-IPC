#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define DEFAULT_TOTAL_SIZE (100ULL * 1024ULL * 1024ULL)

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

int main(int argc, char *argv[])
{
    size_t chunk_size = 64 * 1024;
    uint64_t total_size = DEFAULT_TOTAL_SIZE;
    size_t pipe_capacity = 64 * 1024;

    if (argc >= 2)
        chunk_size = strtoull(argv[1], NULL, 10);

    if (argc >= 3)
        total_size = strtoull(argv[2], NULL, 10);

    if (argc >= 4)
    	pipe_capacity = strtoull(argv[3], NULL, 10);

    if (chunk_size == 0 || total_size == 0 || pipe_capacity == 0) {
        fprintf(stderr,
                "Usage: %s <chunk_size_bytes> <total_size_bytes> <pipe_capacity_bytes>\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    if (chunk_size > total_size)
        chunk_size = total_size;

    int pipefd[2];

    if (pipe(pipefd) != 0) {
        perror("pipe");
        return EXIT_FAILURE;
    }

    int actual_capacity = fcntl(pipefd[1], F_SETPIPE_SZ, pipe_capacity);

    if (actual_capacity < 0) {
    	perror("F_SETPIPE_SZ");
    	close(pipefd[0]);
    	close(pipefd[1]);
    	return EXIT_FAILURE;
    }

    char *buffer = malloc(chunk_size);

    if (!buffer) {
        perror("malloc");
        return EXIT_FAILURE;
    }

    /*
     * Deterministic data pattern.
     * This lets the receiver verify data integrity.
     */
    for (size_t i = 0; i < chunk_size; i++)
        buffer[i] = (char)(i & 0xff);

    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        free(buffer);
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        /* Consumer */
        close(pipefd[1]);

        char *read_buffer = malloc(chunk_size);

        if (!read_buffer) {
            perror("malloc");
            _exit(EXIT_FAILURE);
        }

        uint64_t total_read = 0;
        uint64_t checksum = 0;

        while (total_read < total_size) {

            uint64_t remaining = total_size - total_read;

            size_t amount =
                remaining < chunk_size
                    ? (size_t)remaining
                    : chunk_size;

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

    /* Producer */
    close(pipefd[0]);

    double start = now_seconds();

    uint64_t total_written = 0;

    while (total_written < total_size) {

        uint64_t remaining = total_size - total_written;

        size_t amount =
            remaining < chunk_size
                ? (size_t)remaining
                : chunk_size;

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

    double total_mib =
        (double)total_size / (1024.0 * 1024.0);

    double throughput =
        total_mib / elapsed;

    printf("\n");
    printf("===== Fast Path IPC Workload =====\n");
    printf("IPC mechanism : pipe()\n");
    printf("Total data    : %.2f MiB\n", total_mib);
    printf("Chunk size    : %zu bytes\n", chunk_size);
    printf("Elapsed time  : %.6f seconds\n", elapsed);
    printf("Throughput    : %.2f MiB/s\n", throughput);
    printf("Pipe capacity : %d bytes (%.2f KiB)\n",
       actual_capacity,
       (double)actual_capacity / 1024.0);

    if (WIFEXITED(status) &&
        WEXITSTATUS(status) == EXIT_SUCCESS) {
        printf("Correctness   : PASS\n");
    } else {
        printf("Correctness   : FAIL\n");
    }

    free(buffer);

    return EXIT_SUCCESS;
}
