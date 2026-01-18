#include <iostream>
#include <unistd.h>
#include <cstdlib>
#include <ctime>
using namespace std;
int main()
{
    srand(std::time(nullptr) ^ getpid());

    cout << "Workerstarted with PID: " << getpid() << std::endl;

    int counter = 0;
    while (true)
    {
        cout << "Worker running... counter=" << counter++ << std::endl;
        sleep(1);

        // Random crash
        if (rand() % 10 == 0)
        {
            cerr << "Worker crashing now!" << std::endl;
            std::abort(); // Simulates segfault/crash
        }
    }
}
