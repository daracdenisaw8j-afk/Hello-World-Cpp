
#include <iostream>
#include <windows.h>
#include <random>
#include <string>

using namespace std;

const char* SHM_NAME = "Local\\LabSharedMemory";
const char* SEM_NAME = "Local\\LabSharedSemaphore";
const int LIMIT = 1000;

struct SharedData {
    int counter;
};

void worker(SharedData* data, HANDLE semaphore) {
    mt19937 generator(
        GetCurrentProcessId() ^ GetTickCount()
    );

    uniform_int_distribution<int> random(1, 2);

    while (true) {
        DWORD result = WaitForSingleObject(semaphore, INFINITE);

        if (result != WAIT_OBJECT_0) {
            cerr << "Eroare la asteptarea semaforului." << endl;
            return;
        }

        int start = data->counter + 1;

        while (data->counter < LIMIT && random(generator) == 2) {
            data->counter++;
        }

        int end = data->counter;

        if (!ReleaseSemaphore(semaphore, 1, nullptr)) {
            cerr << "Eroare la eliberarea semaforului." << endl;
            return;
        }

        if (end >= start) {
            cout << "Procesul PID " << GetCurrentProcessId()
                 << " a scris numerele "
                 << start << " - " << end << endl;
        }

        if (end >= LIMIT) {
            break;
        }
    }
}

int main(int argc, char* argv[]) {
    bool childMode = (argc > 1 && string(argv[1]) == "worker");

    HANDLE mapping;
    HANDLE semaphore;

    SharedData* data;

    if (!childMode) {
        mapping = CreateFileMappingA(
            INVALID_HANDLE_VALUE,
            nullptr,
            PAGE_READWRITE,
            0,
            sizeof(SharedData),
            SHM_NAME
        );

        if (mapping == nullptr) {
            cerr << "Eroare la crearea memoriei partajate." << endl;
            return 1;
        }

        data = static_cast<SharedData*>(
            MapViewOfFile(
                mapping,
                FILE_MAP_ALL_ACCESS,
                0,
                0,
                sizeof(SharedData)
            )
        );

        if (data == nullptr) {
            cerr << "Eroare la maparea memoriei." << endl;
            CloseHandle(mapping);
            return 1;
        }

        data->counter = 0;

        semaphore = CreateSemaphoreA(
            nullptr,
            1,
            1,
            SEM_NAME
        );

        if (semaphore == nullptr) {
            cerr << "Eroare la crearea semaforului." << endl;
            UnmapViewOfFile(data);
            CloseHandle(mapping);
            return 1;
        }

        cout << "Memoria partajata a fost creata." << endl;
        cout << "Pornire doua procese..." << endl;

        char exePath[MAX_PATH];

        GetModuleFileNameA(nullptr, exePath, MAX_PATH);

        string command = "\"" + string(exePath) + "\" worker";

        STARTUPINFOA startupInfo{};
        startupInfo.cb = sizeof(startupInfo);

        PROCESS_INFORMATION processInfo{};

        if (!CreateProcessA(
            nullptr,
            command.data(),
            nullptr,
            nullptr,
            FALSE,
            0,
            nullptr,
            nullptr,
            &startupInfo,
            &processInfo
        )) {
            cerr << "Eroare la pornirea celui de-al doilea proces." << endl;
            CloseHandle(semaphore);
            UnmapViewOfFile(data);
            CloseHandle(mapping);
            return 1;
        }

        worker(data, semaphore);

        WaitForSingleObject(processInfo.hProcess, INFINITE);

        CloseHandle(processInfo.hThread);
        CloseHandle(processInfo.hProcess);

        cout << "\nValoarea finala din memorie: "
             << data->counter << endl;

        cout << "Ambele procese s-au incheiat." << endl;

        CloseHandle(semaphore);
        UnmapViewOfFile(data);
        CloseHandle(mapping);
    } else {
        mapping = OpenFileMappingA(
            FILE_MAP_ALL_ACCESS,
            FALSE,
            SHM_NAME
        );

        if (mapping == nullptr) {
            cerr << "Procesul copil nu poate deschide memoria." << endl;
            return 1;
        }

        data = static_cast<SharedData*>(
            MapViewOfFile(
                mapping,
                FILE_MAP_ALL_ACCESS,
                0,
                0,
                sizeof(SharedData)
            )
        );

        if (data == nullptr) {
            cerr << "Procesul copil nu poate mapa memoria." << endl;
            CloseHandle(mapping);
            return 1;
        }

        semaphore = OpenSemaphoreA(
            SEMAPHORE_ALL_ACCESS,
            FALSE,
            SEM_NAME
        );

        if (semaphore == nullptr) {
            cerr << "Procesul copil nu poate deschide semaforul." << endl;
            UnmapViewOfFile(data);
            CloseHandle(mapping);
            return 1;
        }

        worker(data, semaphore);

        CloseHandle(semaphore);
        UnmapViewOfFile(data);
        CloseHandle(mapping);
    }

    return 0;
}

