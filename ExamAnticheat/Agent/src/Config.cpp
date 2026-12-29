#include "Config.hpp"
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

using json = nlohmann::json;

Config Config::load_from_file(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        throw std::runtime_error("Impossibile aprire il file di configurazione: " + filepath);
    }

    json j;
    try {
        file >> j;
    }
    catch (const json::parse_error& e) {
        throw std::runtime_error(std::string("Errore di parsing JSON: ") + e.what());
    }

    if (!j.contains("client_id") || !j["client_id"].is_string() || j["client_id"].get<std::string>().empty()) {
        throw std::runtime_error("Configurazione incompleta: 'client_id' mancante o vuoto.");
    }
    if (!j.contains("server_host") || !j["server_host"].is_string() || j["server_host"].get<std::string>().empty()) {
        throw std::runtime_error("Configurazione incompleta: 'server_host' mancante o vuoto.");
    }
    if (!j.contains("server_port") || !j["server_port"].is_number_unsigned()) {
        throw std::runtime_error("Configurazione incompleta: 'server_port' mancante o non valido.");
    }

    auto port = j["server_port"].get<uint32_t>();
    if (port == 0 || port > 65535) {
        throw std::runtime_error("Configurazione non valida: 'server_port' fuori range (1-65535).");
    }

    Config cfg;
    cfg.client_id = j["client_id"].get<std::string>();
    cfg.server_host = j["server_host"].get<std::string>();
    cfg.server_port = static_cast<uint16_t>(port);
    return cfg;
}