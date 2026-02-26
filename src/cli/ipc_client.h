#pragma once

#include <windows.h>
#include <string>
#include "common/types.h"

namespace kspad {

class IpcClient {
public:
    IpcClient();
    ~IpcClient();

    bool connect();
    bool send(const Command& cmd);
    bool receive(Response& resp);
    void disconnect();

private:
    HANDLE m_pipe = INVALID_HANDLE_VALUE;

    std::string serializeCommand(const Command& cmd);
    bool parseResponse(const std::string& data, Response& resp);
};

} // namespace kspad
