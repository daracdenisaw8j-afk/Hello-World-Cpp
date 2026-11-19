
#include <iostream>
#include <windows.h>
#include <cstdint>

using namespace std;

// Mecanisme de sincronizare Windows
CRITICAL_SECTION cs;
CONDITION_VARIABLE condition;

// Variabile comune
uint64_t next_ticket = 0;
uint64_t serving_ticket = 0;

int active_count = 0;
char active_color = ' ';

struct ThreadData {
    int id;
    char color;
};

// Functia executata de fiecare fir
DWORD WINAPI use_resource(LPVOID arg) {
    ThreadData* data = (ThreadData*)arg;

    int id = data->id;
    char color = data->color;

    EnterCriticalSection(&cs);

    // Fiecare fir primeste un bilet
    uint64_t my_ticket = next_ticket++;

    cout << "Firul " << id << " (" << color
         << ") solicita accesul. Bilet: "
         << my_ticket << endl;

    // Asteapta pana cand ii vine randul
    // si resursa este libera sau utilizata
    // de fire de aceeasi culoare.
    while (my_ticket != serving_ticket ||
           (active_count > 0 && active_color != color)) {

        SleepConditionVariableCS(&condition, &cs, INFINITE);
    }

    // Firul primeste accesul
    serving_ticket++;

    if (active_count == 0) {
        active_color = color;
    }

    active_count++;

    cout << ">>> Firul " << id << " (" << color
         << ") A INTRAT in resursa. "
         << "Fire active: " << active_count << endl;

    WakeAllConditionVariable(&condition);

    LeaveCriticalSection(&cs);

    // Simulam utilizarea finita a resursei
    Sleep(2000);

    EnterCriticalSection(&cs);

    active_count--;

    cout << "<<< Firul " << id << " (" << color
         << ") A IESIT din resursa. "
         << "Fire active: " << active_count << endl;

    // Daca resursa a devenit libera,
    // pot intra fire de orice culoare.
    if (active_count == 0) {
        active_color = ' ';
        WakeAllConditionVariable(&condition);
    }

    LeaveCriticalSection(&cs);

    return 0;
}

int main() {
    const int N = 12;

    HANDLE threads[N];

    ThreadData data[N] = {
        {1, 'A'},
        {2, 'A'},
        {3, 'N'},
        {4, 'N'},
        {5, 'A'},
        {6, 'N'},
        {7, 'N'},
        {8, 'A'},
        {9, 'A'},
        {10, 'N'},
        {11, 'A'},
        {12, 'N'}
    };

    InitializeCriticalSection(&cs);
    InitializeConditionVariable(&condition);

    cout << "=== Problema firelor albe si negre ==="
         << endl << endl;

    // Cream firele
    for (int i = 0; i < N; i++) {
        threads[i] = CreateThread(
            nullptr,
            0,
            use_resource,
            &data[i],
            0,
            nullptr
        );

        if (threads[i] == nullptr) {
            cerr << "Eroare la crearea firului "
                 << i + 1 << endl;
            return 1;
        }

        // Introducem un interval mic intre solicitari
        Sleep(100);
    }

    // Asteptam terminarea tuturor firelor
    WaitForMultipleObjects(N, threads, TRUE, INFINITE);

    for (int i = 0; i < N; i++) {
        CloseHandle(threads[i]);
    }

    cout << endl;
    cout << "Toate firele au terminat executia!"
         << endl;

    DeleteCriticalSection(&cs);

    return 0;
}
