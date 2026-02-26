#include "ipc_server.h"
#include "common/logging.h"
#include "common/json.hpp"

namespace kspad {

IpcServer::IpcServer() = default;

IpcServer::~IpcServer() {
    destroy();
}

bool IpcServer::create() {
    m_overlap.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!m_overlap.hEvent) {
        log::error("Failed to create event for IPC server");
        return false;
    }

    m_pipe = CreateNamedPipeW(
        L"\\\\.\\pipe\\kspad",
        PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
        1,       // max instances
        4096,    // output buffer
        4096,    // input buffer
        0,       // default timeout
        nullptr  // default security
    );

    if (m_pipe == INVALID_HANDLE_VALUE) {
        log::error("Failed to create named pipe: " + std::to_string(GetLastError()));
        return false;
    }

    startConnect();
    log::info("IPC server listening on \\\\.\\pipe\\kspad");
    return true;
}

void IpcServer::destroy() {
    if (m_pipe != INVALID_HANDLE_VALUE) {
        DisconnectNamedPipe(m_pipe);
        CloseHandle(m_pipe);
        m_pipe = INVALID_HANDLE_VALUE;
    }
    if (m_overlap.hEvent) {
        CloseHandle(m_overlap.hEvent);
        m_overlap.hEvent = nullptr;
    }
}

void IpcServer::startConnect() {
    m_connected = false;
    m_connecting = false;

    BOOL result = ConnectNamedPipe(m_pipe, &m_overlap);
    DWORD err = GetLastError();

    if (result) {
        // Connected immediately (unusual with overlapped)
        m_connected = true;
        SetEvent(m_overlap.hEvent);
    } else {
        switch (err) {
            case ERROR_IO_PENDING:
                m_connecting = true;
                break;
            case ERROR_PIPE_CONNECTED:
                // Client connected between CreateNamedPipe and ConnectNamedPipe
                m_connected = true;
                SetEvent(m_overlap.hEvent);
                break;
            default:
                log::error("ConnectNamedPipe failed: " + std::to_string(err));
                break;
        }
    }
}

bool IpcServer::poll(Command& out_cmd) {
    if (m_connecting) {
        DWORD bytes;
        BOOL result = GetOverlappedResult(m_pipe, &m_overlap, &bytes, FALSE);
        if (!result) {
            if (GetLastError() == ERROR_IO_INCOMPLETE) {
                return false; // Still waiting
            }
            log::error("GetOverlappedResult failed: " + std::to_string(GetLastError()));
            DisconnectNamedPipe(m_pipe);
            startConnect();
            return false;
        }
        m_connecting = false;
        m_connected = true;
    }

    if (m_connected) {
        if (readCommand(out_cmd)) {
            return true;
        }
    }
    return false;
}

bool IpcServer::readCommand(Command& cmd) {
    char buffer[4096];
    DWORD bytesRead = 0;
    BOOL result = ReadFile(m_pipe, buffer, sizeof(buffer) - 1, &bytesRead, nullptr);

    if (!result || bytesRead == 0) {
        return false;
    }

    buffer[bytesRead] = '\0';
    return parseCommand(std::string(buffer, bytesRead), cmd);
}

void IpcServer::respond(const Response& resp) {
    if (!m_connected) return;

    std::string json = serializeResponse(resp);
    DWORD bytesWritten = 0;
    WriteFile(m_pipe, json.c_str(), (DWORD)json.size(), &bytesWritten, nullptr);
    FlushFileBuffers(m_pipe);

    DisconnectNamedPipe(m_pipe);
    m_connected = false;
    startConnect();
}

bool IpcServer::parseCommand(const std::string& data, Command& cmd) {
    try {
        auto j = nlohmann::json::parse(data);
        std::string type_str = j.at("type").get<std::string>();

        if (type_str == "toggle")     cmd.type = CommandType::Toggle;
        else if (type_str == "show")  cmd.type = CommandType::Show;
        else if (type_str == "hide")  cmd.type = CommandType::Hide;
        else if (type_str == "hide-all")  cmd.type = CommandType::HideAll;
        else if (type_str == "status")    cmd.type = CommandType::Status;
        else if (type_str == "status-all") cmd.type = CommandType::StatusAll;
        else if (type_str == "reload")    cmd.type = CommandType::Reload;
        else if (type_str == "quit")      cmd.type = CommandType::Quit;
        else {
            log::warn("Unknown command type: " + type_str);
            return false;
        }

        if (j.contains("name")) {
            cmd.scratchpad_name = j.at("name").get<std::string>();
        }
        return true;
    } catch (const std::exception& e) {
        log::error("Failed to parse command: " + std::string(e.what()));
        return false;
    }
}

std::string IpcServer::serializeResponse(const Response& resp) {
    nlohmann::json j;
    j["success"] = resp.success;
    j["message"] = resp.message;
    return j.dump();
}

} // namespace kspad
