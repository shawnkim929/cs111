#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char *argv[])
{
        if (argc < 2) {
                return EINVAL;
        }

        int num_cmds = argc - 1;
        int pipe_fds[2 * (num_cmds - 1)];

        // Create all necessary pipes
        for (int i = 0; i < num_cmds - 1; i++) {
                if (pipe(pipe_fds + i * 2) < 0) {
                        perror("pipe");
                        exit(errno);
                }
        }

        for (int i = 0; i < num_cmds; i++) {
                pid_t pid = fork();
                if (pid < 0) {
                        perror("fork");
                        exit(errno);
                }

                if (pid == 0) { // Child process
                                // If not the first command, redirect stdin to previous pipe's read end
                        if (i > 0) {
                                dup2(pipe_fds[(i - 1) * 2], STDIN_FILENO);
                        }

                        // If not the last command, redirect stdout to current pipe's write end
                        if (i < num_cmds - 1) {
                                dup2(pipe_fds[i * 2 + 1], STDOUT_FILENO);
                        }

                        // Close all pipe file descriptors in the child                        
                        for (int j = 0; j < 2 * (num_cmds - 1); j++) {
                                close(pipe_fds[j]);
                        }

                        // Execute the command using execlp                        execlp(argv[i + 1], argv[i + 1], NULL);
                        perror("exec");
                        exit(errno);
                }
        }

        // Parent closes all pipe fds so children see EOF 
        for (int i = 0; i < 2 * (num_cmds - 1); i++) {
                close(pipe_fds[i]);
        }

        // Wait for all children to prevent orphans
        for (int i = 0; i < num_cmds; i++) {
                wait(NULL);
        }

        return 0;
}
