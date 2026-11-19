#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// parent (write) ----> (read) child

int main(void) {
    int pipefd[2];  // pipefd[0] = READ fd, pipefd[1] = WRITE fd
    char buffer[100];

    // 1. Create the pipe before forking, so both processes get both ends
    if (pipe(pipefd) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    // 2. Fork the process
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        // --- CHILD (receiver) ---
        // Close the unused write end; otherwise read() never returns 0
        close(pipefd[1]);

        // Read until end of file: read() returns 0 once every write end is closed
        ssize_t n;
        while ((n = read(pipefd[0], buffer, sizeof(buffer) - 1)) > 0) {
            buffer[n] = '\0';
            printf("Child received: %s\n", buffer);
        }

        close(pipefd[0]);
        exit(EXIT_SUCCESS);
    } else {
        // --- PARENT (sender) ---
        close(pipefd[0]);  // close the unused read end

        const char *message = "Hello from the parent process!";
        write(pipefd[1], message, strlen(message));

        close(pipefd[1]);  // the last write end closes: the child's read() returns 0
        wait(NULL);        // wait for the child before exiting
    }
    return 0;
}