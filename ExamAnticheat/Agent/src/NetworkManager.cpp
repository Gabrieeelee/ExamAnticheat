#include "NetworkManager.hpp"
#include <iostream>
#include <vector>
#include <ws2tcpip.h>

NetworkManager::NetworkManager() {
    WSADATA wsa_data{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) == 0) {
        wsa_initialized_ = true;
    }
    else {
        std::cerr << "[NET] Errore WSAStartup\n";
    }
}

NetworkManager::~NetworkManager() {
    disconnect();
    if (wsa_initialized_) {
        WSACleanup();
    }
}

bool NetworkManager::connect_to_server(const std::string& host, uint16_t port) {
    if (!wsa_initialized_) return false;
    disconnect();

    sock_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock_ == INVALID_SOCKET) {
        std::cerr << "[NET] Errore creazione socket: " << WSAGetLastError() << "\n";
        return false;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    if (inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr) <= 0) {
        std::cerr << "[NET] Indirizzo IP non valido: " << host << "\n";
        disconnect();
        return false;
    }

    if (connect(sock_, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "[NET] Connessione fallita a " << host << ":" << port
            << " (codice " << WSAGetLastError() << ")\n";
        disconnect();
        return false;
    }

    return true;
}

void NetworkManager::disconnect() {
    if (sock_ != INVALID_SOCKET) {
        closesocket(sock_);
        sock_ = INVALID_SOCKET;
    }
}

bool NetworkManager::is_connected() const {
    return sock_ != INVALID_SOCKET;
}

bool NetworkManager::send_all(const char* data, size_t length) {
    size_t total_sent = 0;
    while (total_sent < length) {
        int sent = send(sock_, data + total_sent, static_cast<int>(length - total_sent), 0);
        if (sent == SOCKET_ERROR || sent == 0) {
            return false;
        }
        total_sent += static_cast<size_t>(sent);
    }
    return true;
}

bool NetworkManager::recv_all(char* buffer, size_t length) {
    size_t total_received = 0;
    while (total_received < length) {
        int recvd = recv(sock_, buffer + total_received, static_cast<int>(length - total_received), 0);
        if (recvd <= 0) { // 0 = connessione chiusa dal server, <0 = errore
            return false;
        }
        total_received += static_cast<size_t>(recvd);
    }
    return true;
}

bool NetworkManager::send_json(const nlohmann::json& msg) {
    if (!is_connected()) return false;

    std::string payload = msg.dump();
    uint32_t net_len = htonl(static_cast<uint32_t>(payload.size()));

    // 1. Invia i 4 byte di lunghezza (big-endian)
    if (!send_all(reinterpret_cast<const char*>(&net_len), sizeof(net_len))) {
        return false;
    }
    // 2. Invia il corpo JSON UTF-8
    return send_all(payload.data(), payload.size());
}

bool NetworkManager::receive_json(nlohmann::json& out_msg) {
    if (!is_connected()) return false;

    uint32_t net_len = 0;
    if (!recv_all(reinterpret_cast<char*>(&net_len), sizeof(net_len))) {
        return false;
    }

    uint32_t len = ntohl(net_len);
    constexpr uint32_t MAX_MESSAGE_SIZE = 1024 * 1024; // Limite di sicurezza: 1 MB
    if (len == 0 || len > MAX_MESSAGE_SIZE) {
        std::cerr << "[NET] Lunghezza messaggio non valida: " << len << "\n";
        return false;
    }

    std::vector<char> buffer(len);
    if (!recv_all(buffer.data(), len)) {
        return false;
    }

    try {
        out_msg = nlohmann::json::parse(buffer.begin(), buffer.end());
        return true;
    }
    catch (const nlohmann::json::parse_error& e) {
        std::cerr << "[NET] JSON ricevuto non valido: " << e.what() << "\n";
        return false;
    }
}