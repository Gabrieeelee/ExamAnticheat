#include "NetworkManager.hpp"
#include <iostream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

int main() {
    NetworkManager net;

    std::cout << "Connessione a 127.0.0.1:9000...\n";
    if (!net.connect_to_server("127.0.0.1", 9000)) {
        std::cerr << "Assicurati che il server Python sia avviato sulla porta 9000.\n";
        return 1;
    }
    std::cout << "Connesso!\n";

    // 1. Invio HELLO
    json hello_msg = {
        { "version", 1 },
        { "message_type", "HELLO" },
        { "payload",{
            { "client_id", "PC-02" }
        } }
    };

    if (net.send_json(hello_msg)) {
        std::cout << "HELLO inviato. Attesa risposta dal server...\n";
        json response;
        if (net.receive_json(response)) {
            std::cout << "Risposta ricevuta:\n" << response.dump(2) << "\n";
        }
    }

    return 0;
}