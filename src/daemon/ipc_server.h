#pragma once

#include <windows.h>
#include <string>
#include <functional>
#include "common/types.h"

namespace kspad {

class IpcServer {
public:
    IpcServer();
    ~IpcServer();

    bool create();
    void destroy();

    // Get the event handle for WaitForMultipleObjects
    HANDLE getEvent() const { return m_overlap.hEvent; }

    // Non-blocking poll: check for incoming connection and read command.
    // Returns true if a command was received.
    bool poll(Command& out_cmd);

    // Send response back to the connected client, then disconnect and reconnect pipe.
    void respond(const Response& resp);

private:
    HANDLE m_pipe = INVALID_HANDLE_VALUE;
    OVERLAPPED m_overlap{};
    bool m_connecting = false;
    bool m_connected = false;

    void startConnect();
    bool readCommand(Command& cmd);
    bool parseCommand(const std::string& json, Command& cmd);
    std::string serializeResponse(const Response& resp);
};

} // namespace kspad
