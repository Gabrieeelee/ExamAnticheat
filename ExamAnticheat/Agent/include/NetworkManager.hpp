#pragma once
#include <cstdint>
#include <nlohmann/json.hpp>
#include <string>
#include <winsock2.h>

class NetworkManager {
public:
    NetworkManager();
    ~NetworkManager();

    NetworkManager(const NetworkManager&) = delete;
    NetworkManager& operator=(const NetworkManager&) = delete;

    bool connect_to_server(const std::string& host, uint16_t port);
    void disconnect();
    bool is_connected() const;

    bool send_json(const nlohmann::json& msg);
    bool receive_json(nlohmann::json& out_msg);

private:
    bool send_all(const char* data, size_t length);
    bool recv_all(char* buffer, size_t length);

    SOCKET sock_ = INVALID_SOCKET;
    bool wsa_initialized_ = false;
};