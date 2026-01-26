#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <cstdlib>

pid_t start_worker(const char *program, int stdout_pipe[2], int stderr_pipe[2])
{
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork failed");
        exit(1);
    }

    if (pid == 0)
    {
        // Child process
        // Close read ends(child doesn't read)
        close(stdout_pipe[0]);
        close(stderr_pipe[0]);

        // Redirect stdout to pipe write end
        dup2(stdout_pipe[1], STDOUT_FILENO);
        close(stdout_pipe[1]);

        // Redirect stderr to pipe write end
        dup2(stderr_pipe[1], STDERR_FILENO);
        close(stderr_pipe[1]);

        // Execute the worker program
        execl(program, program, nullptr);

        // If exec fails
        perror("exec failed");
        _exit(127);
    }

    // Parent process
    // Close write ends(parent doesn't write)
    close(stdout_pipe[1]);
    close(stderr_pipe[1]);

    return pid;
}

void drain_pipe(int fd, const char *label)
{
    const int buf_size = 1024;
    char buffer[buf_size];
    ssize_t bytes_read;

    while ((bytes_read = read(fd, buffer, buf_size - 1)) > 0)
    {
        buffer[bytes_read] = '\0'; // Null-terminate the string
        std::cout << "[" << label << "] " << buffer;
    }
}
int main()
{
    const char *program = "./worker";

    while (true)
    {
        // Create pipes before fork
        int stdout_pipe[2];
        int stderr_pipe[2];

        if (pipe(stdout_pipe) == -1)
        {
            perror("stdout pipe creation failed");
            exit(1);
        }

        if (pipe(stderr_pipe) == -1)
        {
            perror("stderr pipe creation failed");
            exit(1);
        }

        std::cout << "Supervisor: starting worker..." << std::endl;
        pid_t child = start_worker(program, stdout_pipe, stderr_pipe);

        int status;
        pid_t died = waitpid(child, &status, 0); // Block until child exits

        if (died == -1)
        {
            perror("waitpid failed");
            exit(1);
        }

        // Child has exited, now drain the pipes
        std::cout << "\n--- Captured output ---\n"
                  << std::endl;
        drain_pipe(stdout_pipe[0], "STDOUT");
        drain_pipe(stderr_pipe[0], "STDERR");
        std::cout << "--- End of captured output ---\n"
                  << std::endl;

        // Close read ends after draining
        close(stdout_pipe[0]);
        close(stderr_pipe[0]);

        if (WIFEXITED(status))
        {
            std::cout << "Worker exited normally with code "
                      << WEXITSTATUS(status) << std::endl;
        }
        else if (WIFSIGNALED(status))
        {
            std::cout << "Worker crashed with signal "
                      << WTERMSIG(status) << std::endl;
        }

        std::cout << "Supervisor: restarting worker in 1 second...\n"
                  << std::endl;
        sleep(1);
    }
}
