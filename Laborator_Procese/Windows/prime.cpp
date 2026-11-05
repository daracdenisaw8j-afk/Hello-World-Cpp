#include <windows.h>
#include <iostream>
#include <vector>
#include <cstdio>

using namespace std;

const int NUM_PROCESE = 10;

struct Interval {
    int start;
    int end;
};

bool writeAll(HANDLE pipe, const void* data, DWORD size) {
    const char* p = (const char*)data;

    while (size > 0) {
        DWORD written = 0;
        if (!WriteFile(pipe, p, size, &written, nullptr) || written == 0)
            return false;

        p += written;
        size -= written;
    }

    return true;
}

bool readAll(HANDLE pipe, void* data, DWORD size) {
    char* p = (char*)data;

    while (size > 0) {
        DWORD received = 0;
        if (!ReadFile(pipe, p, size, &received, nullptr) || received == 0)
            return false;

        p += received;
        size -= received;
    }

    return true;
}

bool estePrim(int n) {
    if (n < 2)
        return false;

    for (int d = 2; d * d <= n; d++) {
        if (n % d == 0)
            return false;
    }

    return true;
}

int procesCopil() {
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    Interval interval;

    if (!readAll(input, &interval, sizeof(interval)))
        return 1;

    vector<int> prime;

    for (int i = interval.start; i <= interval.end; i++) {
        if (estePrim(i))
            prime.push_back(i);
    }

    int count = (int)prime.size();

    if (!writeAll(output, &count, sizeof(count)))
        return 1;

    if (count > 0 &&
        !writeAll(output, prime.data(), count * sizeof(int)))
        return 1;

    return 0;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && string(argv[1]) == "--child")
        return procesCopil();

    HANDLE pipeIntrare[NUM_PROCESE];
    HANDLE pipeIesire[NUM_PROCESE];
    HANDLE procese[NUM_PROCESE];
    HANDLE threaduri[NUM_PROCESE];

    char caleExecutabil[MAX_PATH];

    if (GetModuleFileNameA(nullptr, caleExecutabil, MAX_PATH) == 0) {
        cerr << "Eroare la obtinerea caii executabilului.\n";
        return 1;
    }

    char comanda[MAX_PATH + 30];
    snprintf(comanda, sizeof(comanda), "\"%s\" --child", caleExecutabil);

    for (int i = 0; i < NUM_PROCESE; i++) {
        SECURITY_ATTRIBUTES sa{};
        sa.nLength = sizeof(sa);
        sa.bInheritHandle = TRUE;

        HANDLE copilCiteste, parinteScrie;
        HANDLE parinteCiteste, copilScrie;

        if (!CreatePipe(&copilCiteste, &parinteScrie, &sa, 0) ||
            !CreatePipe(&parinteCiteste, &copilScrie, &sa, 0)) {
            cerr << "Eroare la crearea pipe-urilor.\n";
            return 1;
        }

        SetHandleInformation(parinteScrie, HANDLE_FLAG_INHERIT, 0);
        SetHandleInformation(parinteCiteste, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOA si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = copilCiteste;
        si.hStdOutput = copilScrie;
        si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

        PROCESS_INFORMATION pi{};

        BOOL succes = CreateProcessA(
            nullptr,
            comanda,
            nullptr,
            nullptr,
            TRUE,
            CREATE_NO_WINDOW,
            nullptr,
            nullptr,
            &si,
            &pi
        );

        CloseHandle(copilCiteste);
        CloseHandle(copilScrie);

        if (!succes) {
            cerr << "Eroare la crearea procesului " << i + 1
                 << ": " << GetLastError() << "\n";
            CloseHandle(parinteScrie);
            CloseHandle(parinteCiteste);
            return 1;
        }

        pipeIntrare[i] = parinteScrie;
        pipeIesire[i] = parinteCiteste;
        procese[i] = pi.hProcess;
        threaduri[i] = pi.hThread;
    }

    cout << "Au fost create 10 procese copil.\n\n";

    for (int i = 0; i < NUM_PROCESE; i++) {
        Interval interval;
        interval.start = i * 1000 + 1;
        interval.end = (i + 1) * 1000;

        writeAll(pipeIntrare[i], &interval, sizeof(interval));
        CloseHandle(pipeIntrare[i]);

        cout << "Procesul " << i + 1 << " verifica intervalul "
             << interval.start << " - " << interval.end << "\n";
    }

    cout << "\nNumere prime gasite:\n";

    int total = 0;

    for (int i = 0; i < NUM_PROCESE; i++) {
        int count = 0;

        if (!readAll(pipeIesire[i], &count, sizeof(count))) {
            cerr << "Eroare la citirea rezultatului procesului "
                 << i + 1 << "\n";
            return 1;
        }

        vector<int> prime(count);

        if (count > 0 &&
            !readAll(pipeIesire[i], prime.data(), count * sizeof(int))) {
            cerr << "Eroare la citirea numerelor prime.\n";
            return 1;
        }

        cout << "\nProcesul " << i + 1 << ": ";

        for (int p : prime) {
            cout << p << " ";
        }

        total += count;

        CloseHandle(pipeIesire[i]);
    }

    cout << "\n\nTotal numere prime gasite: " << total << "\n";

    for (int i = 0; i < NUM_PROCESE; i++) {
        WaitForSingleObject(procese[i], INFINITE);
        CloseHandle(procese[i]);
        CloseHandle(threaduri[i]);
    }

    return 0;
}
