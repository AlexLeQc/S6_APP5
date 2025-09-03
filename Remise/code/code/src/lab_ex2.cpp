#include <cstdio>
#include <thread>
#include <mutex>
#include <queue>
#include <cstdlib>      // rand
#include <condition_variable>

namespace {
    std::queue<int> queue_;
    std::mutex      mutex_;
    std::condition_variable cond_var_; // Pour la synchronisation.
}

void add_to_queue(int v)
{
    // Fournit un accès synchronisé à queue_ pour l'ajout de valeurs.
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(v);
    }
    
    cond_var_.notify_one(); // Notifie un consommateur potentiel.
}

void prod()
{
    // Produit 100 nombres aléatoires de 1000 à 2000 et les ajoute
    // à une file d'attente (queue_) pour traitement.
    // À la fin, transmet "0", ce qui indique que le travail est terminé.

    for (int i = 0; i < 100; ++i)
    {
        int r = rand() % 1001 + 1000;
        add_to_queue(r);

        // Bloque le fil pour 50 ms:
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    add_to_queue(0);
}

void cons()
{
    while (true)
    {
         std::unique_lock<std::mutex> lock(mutex_);
        cond_var_.wait(lock, [] { return !queue_.empty(); });

        int v = queue_.front();
        queue_.pop();
        lock.unlock();

        printf("Reçu: %d\n", v);

        if (v == 0)
            break;
    }

}

int main(int argc, char** argv)
{
    std::thread t_prod(prod);
    std::thread t_cons(cons);

    t_prod.join();
    t_cons.join();

    return 0;
}

