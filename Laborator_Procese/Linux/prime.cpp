
#include <iostream>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <vector>
#include <cerrno>
#include <cstdlib>

using namespace std;

struct Interval {
    int start;
    int end;
};

bool writeAll(int fd, const void* data, size_t size) {
    const char* ptr = static_cast<const char*>(data);

    while (size > 0) {
        ssize_t n = write(fd, ptr, size);

        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }

        if (n == 0) return false;

        ptr += n;
        size -= n;
    }

    return true;
}

bool readAll(int fd, void* data, size_t size) {
    char* ptr = static_cast<char*>(data);

    while (size > 0) {
        ssize_t n = read(fd, ptr, size);

        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }

        if (n == 0) return false;

        ptr += n;
        size -= n;
    }

    return true;
}

bool isPrime(int number) {
    if (number < 2) return false;

    for (int i = 2; i * i <= number; i++) {
        if (number % i == 0) return false;
    }

    return true;
}

int main() {
    const int PROCESS_COUNT = 10;
    const int LIMIT = 10000;

    int parentToChild[PROCESS_COUNT][2];
    int childToParent[PROCESS_COUNT][2];
    pid_t processes[PROCESS_COUNT];

    // Cream pipe-urile pentru cele 10 procese.
    for (int i = 0; i < PROCESS_COUNT; i++) {
        if (pipe(parentToChild[i]) == -1 ||
            pipe(childToParent[i]) == -1) {
            cerr << "Eroare la crearea pipe-urilor!\n";
            return 1;
        }
    }

    // Cream cele 10 procese copil.
    for (int i = 0; i < PROCESS_COUNT; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            cerr << "Eroare la crearea procesului!\n";
            return 1;
        }

        if (pid == 0) {
            // Proces copil.
            for (int j = 0; j < PROCESS_COUNT; j++) {
                close(parentToChild[j][1]);
                close(childToParent[j][0]);

                if (j != i) {
                    close(parentToChild[j][0]);
                    close(childToParent[j][1]);
                }
            }

            Interval interval;

            if (!readAll(parentToChild[i][0],
                         &interval, sizeof(interval))) {
                close(parentToChild[i][0]);
                close(childToParent[i][1]);
                _exit(1);
            }

            close(parentToChild[i][0]);

            vector<int> primes;

            for (int number = interval.start;
                 number <= interval.end; number++) {
                if (isPrime(number)) {
                    primes.push_back(number);
                }
            }

            int count = static_cast<int>(primes.size());

            // Trimitem numarul de prime si apoi valorile.
            bool ok = writeAll(childToParent[i][1],
                               &count, sizeof(count));

            if (ok && count > 0) {
                ok = writeAll(childToParent[i][1],
                              primes.data(),
                              count * sizeof(int));
            }

            close(childToParent[i][1]);
            _exit(ok ? 0 : 1);
        }

        processes[i] = pid;
    }

    // Procesul principal inchide capetele folosite de copii.
    for (int i = 0; i < PROCESS_COUNT; i++) {
        close(parentToChild[i][0]);
        close(childToParent[i][1]);
    }

    // Trimitem fiecarui proces intervalul sau.
    for (int i = 0; i < PROCESS_COUNT; i++) {
        Interval interval;
        interval.start = i * 1000 + 1;
        interval.end = (i + 1) * 1000;

        writeAll(parentToChild[i][1],
                 &interval, sizeof(interval));

        close(parentToChild[i][1]);
    }

    cout << "Numere prime pana la " << LIMIT << ":\n\n";

    int total = 0;

    // Primim si afisam rezultatele fiecarui proces.
    for (int i = 0; i < PROCESS_COUNT; i++) {
        int count = 0;

        if (!readAll(childToParent[i][0],
                     &count, sizeof(count))) {
            cerr << "Eroare la citirea rezultatului procesului "
                 << i + 1 << "!\n";
            close(childToParent[i][0]);
            continue;
        }

        vector<int> primes(count);

        if (count > 0 &&
            !readAll(childToParent[i][0],
                     primes.data(), count * sizeof(int))) {
            cerr << "Eroare la citirea numerelor prime!\n";
            close(childToParent[i][0]);
            continue;
        }

        cout << "Procesul " << i + 1 << " ("
             << i * 1000 + 1 << " - " << (i + 1) * 1000
             << "): ";

        for (int prime : primes) {
            cout << prime << " ";
        }

        cout << "\n";
        total += count;

        close(childToParent[i][0]);
    }

    // Asteptam terminarea tuturor proceselor copil.
    for (int i = 0; i < PROCESS_COUNT; i++) {
        waitpid(processes[i], nullptr, 0);
    }

    cout << "\nTotal numere prime gasite: " << total << "\n";

    return 0;
}

