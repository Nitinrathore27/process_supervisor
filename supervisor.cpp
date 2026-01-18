#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <cstdlib>

pid_t start_worker(const char *program)
{
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork failed");
        exit(1);
    }

    if (pid == 0)
    {
        // Child
        execl(program, program, nullptr);

        // If exec fails
        perror("exec failed");
        _exit(127);
    }

    // Parent
    return pid;
}

int main()
{
    const char *program = "./worker";

    while (true)
    {
        std::cout << "Supervisor: starting worker..." << std::endl;
        pid_t child = start_worker(program);

        int status;
        pid_t died = waitpid(child, &status, 0); // Block until child exits

        if (died == -1)
        {
            perror("waitpid failed");
            exit(1);
        }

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
