
#include <iostream>
#include <pthread.h>
#include <unistd.h>
#include <cstdint>
#include <ctime>

using namespace std;

// Sincronizare
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t condition = PTHREAD_COND_INITIALIZER;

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
void* use_resource(void* arg) {
    ThreadData* data = (ThreadData*)arg;

    int id = data->id;
    char color = data->color;

    pthread_mutex_lock(&mutex);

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
        pthread_cond_wait(&condition, &mutex);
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

    // Trebuie trezit urmatorul fir din coada
    pthread_cond_broadcast(&condition);

    pthread_mutex_unlock(&mutex);

    // Simulam utilizarea finita a resursei
    sleep(2);

    pthread_mutex_lock(&mutex);

    active_count--;

    cout << "<<< Firul " << id << " (" << color
         << ") A IESIT din resursa. "
         << "Fire active: " << active_count << endl;

    // Daca resursa a devenit libera,
    // pot intra fire de orice culoare.
    if (active_count == 0) {
        active_color = ' ';
        pthread_cond_broadcast(&condition);
    }

    pthread_mutex_unlock(&mutex);

    return nullptr;
}

int main() {
    const int N = 12;

    pthread_t threads[N];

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

    cout << "=== Problema firelor albe si negre ==="
         << endl << endl;

    // Cream firele
    for (int i = 0; i < N; i++) {
        pthread_create(&threads[i], nullptr,
                       use_resource, &data[i]);

        // Introducem un interval mic intre solicitari
        usleep(100000);
    }

    // Asteptam terminarea tuturor firelor
    for (int i = 0; i < N; i++) {
        pthread_join(threads[i], nullptr);
    }

    cout << endl;
    cout << "Toate firele au terminat executia!"
         << endl;

    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&condition);

    return 0;
}
