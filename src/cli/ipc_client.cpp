#include "ipc_client.h"
#include "common/json.hpp"

namespace kspad {

IpcClient::IpcClient() = default;

IpcClient::~IpcClient() {
    disconnect();
}

bool IpcClient::connect() {
    m_pipe = CreateFileW(
        L"\\\\.\\pipe\\kspad",
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        0,
        nullptr
    );

    if (m_pipe == INVALID_HANDLE_VALUE) {
        return false;
    }

    DWORD mode = PIPE_READMODE_MESSAGE;
    SetNamedPipeHandleState(m_pipe, &mode, nullptr, nullptr);
    return true;
}

bool IpcClient::send(const Command& cmd) {
    if (m_pipe == INVALID_HANDLE_VALUE) return false;

    std::string json = serializeCommand(cmd);
    DWORD bytesWritten = 0;
    return WriteFile(m_pipe, json.c_str(), (DWORD)json.size(), &bytesWritten, nullptr) != 0;
}

bool IpcClient::receive(Response& resp) {
    if (m_pipe == INVALID_HANDLE_VALUE) return false;

    char buffer[4096];
    DWORD bytesRead = 0;
    BOOL result = ReadFile(m_pipe, buffer, sizeof(buffer) - 1, &bytesRead, nullptr);

    if (!result || bytesRead == 0) return false;

    buffer[bytesRead] = '\0';
    return parseResponse(std::string(buffer, bytesRead), resp);
}

void IpcClient::disconnect() {
    if (m_pipe != INVALID_HANDLE_VALUE) {
        CloseHandle(m_pipe);
        m_pipe = INVALID_HANDLE_VALUE;
    }
}

std::string IpcClient::serializeCommand(const Command& cmd) {
    nlohmann::json j;
    switch (cmd.type) {
        case CommandType::Toggle:    j["type"] = "toggle"; break;
        case CommandType::Show:      j["type"] = "show"; break;
        case CommandType::Hide:      j["type"] = "hide"; break;
        case CommandType::HideAll:   j["type"] = "hide-all"; break;
        case CommandType::Status:    j["type"] = "status"; break;
        case CommandType::StatusAll: j["type"] = "status-all"; break;
        case CommandType::Reload:    j["type"] = "reload"; break;
        case CommandType::Quit:      j["type"] = "quit"; break;
    }
    if (!cmd.scratchpad_name.empty()) {
        j["name"] = cmd.scratchpad_name;
    }
    return j.dump();
}

bool IpcClient::parseResponse(const std::string& data, Response& resp) {
    try {
        auto j = nlohmann::json::parse(data);
        resp.success = j.at("success").get<bool>();
        resp.message = j.at("message").get<std::string>();
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace kspad
