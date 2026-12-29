#include<cassert>
#include<EventQueue.hpp>
#include<iostream>
#include<random>
#include<thread>
#include<chrono>
#include<vector>
#include<syncstream>

void testSequential() {
	EventQueue<int> queue(3);

	size_t size = queue.size();
	assert(size == 0);

	assert(queue.push(10) == true);

	assert(queue.push(20) == true);

	assert(queue.push(30) == true);

	assert(queue.push(40) == false);

	assert(queue.push(50) == false);

	assert(queue.dropped_count() == 2);

	assert(queue.size() == 3);

	queue.close();

	assert(queue.push(60) == false);

	assert(queue.pop() == 10);

	assert(queue.pop() == 20);

	assert(queue.pop() == 30);

	assert(queue.pop() == std::nullopt);

	assert(queue.size() == 0);

    std::cout << "[OK] Test sequenziale\n";

	return;
}

void testConcurrent() {
    EventQueue<int> queue(10);
    std::vector<int> ricevuti;
    bool tuttiInseriti = true;

    
    std::thread consumer([&queue, &ricevuti]() {
        while (auto valore = queue.pop()) {
            ricevuti.push_back(*valore);
            std::osyncstream(std::cout) << "[CONSUMER] Ricevuto " << *valore << '\n';
        }
        std::osyncstream(std::cout) << "[CONSUMER] Terminato\n";
        });

    std::thread producer([&queue, &tuttiInseriti]() {
        for (int i = 1; i <= 5; ++i) {
            if (!queue.push(i)) {
                tuttiInseriti = false;
                break; 
            }
            std::osyncstream(std::cout) << "[PRODUCER] Inserito " << i << '\n';

            if (i < 5) {
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
        }
        queue.close();
        std::osyncstream(std::cout) << "[PRODUCER] Coda chiusa\n";
        });

    producer.join();
    consumer.join();

    // Ora entrambi i thread hanno terminato e possiamo leggere i risultati.
    assert(tuttiInseriti);
    assert((ricevuti==std::vector<int>{1, 2, 3, 4, 5}));
    assert(queue.size() == 0);
	assert(queue.dropped_count() == 0);
    std::cout << "[OK] Test concorrente\n";
}


int main() {
	testSequential();
	testConcurrent();
	std::cout << "[OK] Tutti i test sono stati superati con successo!\n";
	return 0;
}