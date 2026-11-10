
#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <random>
#include <ctime>
#include <cerrno>

using namespace std;

const char* SHM_NAME = "/lab_shared_memory";
const int LIMIT = 1000;

struct SharedData {
    int counter;
    sem_t semaphore;
};

void worker(SharedData* data) {
    mt19937 generator(
        static_cast<unsigned>(time(nullptr) ^ getpid())
    );

    uniform_int_distribution<int> random(1, 2);

    while (true) {
        if (sem_wait(&data->semaphore) == -1) {
            perror("sem_wait");
            _exit(1);
        }

        int start = data->counter + 1;

        while (data->counter < LIMIT && random(generator) == 2) {
            data->counter++;
        }

        int end = data->counter;

        if (sem_post(&data->semaphore) == -1) {
            perror("sem_post");
            _exit(1);
        }

        if (end >= start) {
            cout << "Procesul PID " << getpid()
                 << " a scris numerele "
                 << start << " - " << end << endl;
        }

        if (end >= LIMIT) {
            break;
        }
    }

    _exit(0);
}

int main() {
    shm_unlink(SHM_NAME);

    int fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);

    if (fd == -1) {
        perror("shm_open");
        return 1;
    }

    if (ftruncate(fd, sizeof(SharedData)) == -1) {
        perror("ftruncate");
        return 1;
    }

    SharedData* data = static_cast<SharedData*>(
        mmap(nullptr, sizeof(SharedData),
             PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0)
    );

    if (data == MAP_FAILED) {
        perror("mmap");
        return 1;
    }

    data->counter = 0;

    if (sem_init(&data->semaphore, 1, 1) == -1) {
        perror("sem_init");
        return 1;
    }

    cout << "Memoria partajata a fost creata." << endl;
    cout << "Pornire doua procese..." << endl;

    pid_t pid1 = fork();

    if (pid1 == 0) {
        worker(data);
    }

    if (pid1 == -1) {
        perror("fork");
        return 1;
    }

    pid_t pid2 = fork();

    if (pid2 == 0) {
        worker(data);
    }

    if (pid2 == -1) {
        perror("fork");
        return 1;
    }

    waitpid(pid1, nullptr, 0);
    waitpid(pid2, nullptr, 0);

    cout << "\nValoarea finala din memorie: "
         << data->counter << endl;

    cout << "Ambele procese s-au incheiat." << endl;

    sem_destroy(&data->semaphore);
    munmap(data, sizeof(SharedData));
    close(fd);
    shm_unlink(SHM_NAME);

    return 0;
}

