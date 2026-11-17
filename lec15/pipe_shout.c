#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    int pipefd[2];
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
        // --- CHILD (receiver): shouts back whatever comes through the pipe ---
        // Close the unused write end; otherwise read() never returns 0
        close(pipefd[1]);

        ssize_t n;
        while ((n = read(pipefd[0], buffer, sizeof(buffer))) > 0) {
            for (ssize_t i = 0; i < n; i++) {
                buffer[i] = toupper((unsigned char)buffer[i]);
            }
            printf("  [child %d] ", getpid());
            fflush(stdout);
            write(STDOUT_FILENO, buffer, n);
        }

        // read() returned 0: every write end is closed
        printf("  [child %d] pipe closed, bye!\n", getpid());
        close(pipefd[0]);
        exit(EXIT_SUCCESS);
    } else {
        // --- PARENT (sender): forwards each line you type into the pipe ---
        close(pipefd[0]);  // close the unused read end
        printf("[parent %d] type something (Ctrl-D to stop):\n", getpid());

        ssize_t n;
        while ((n = read(STDIN_FILENO, buffer, sizeof(buffer))) > 0) {
            write(pipefd[1], buffer, n);
        }

        printf("[parent %d] closing the write end...\n", getpid());
        close(pipefd[1]);  // the last write end closes: the child's read() returns 0
        wait(NULL);        // wait for the child before exiting
        printf("[parent %d] child is done\n", getpid());
    }
    return 0;
}
