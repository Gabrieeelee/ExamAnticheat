#pragma once
#include <cstdint>
#include <string>

struct Config {
    std::string client_id;
    std::string server_host;
    uint16_t server_port = 0;

    static Config load_from_file(const std::string& filepath);
};