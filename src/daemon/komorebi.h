#pragma once

#include <windows.h>
#include <string>

namespace kspad {

class KomorebiIntegration {
public:
    KomorebiIntegration();
    ~KomorebiIntegration();

    bool initialize();
    void shutdown();

    // Get the event handle for WaitForMultipleObjects
    HANDLE getEvent() const { return m_overlap.hEvent; }
    bool isActive() const { return m_pipe != INVALID_HANDLE_VALUE; }

    // Non-blocking poll for Komorebi event.
    // Returns true if an event was read, populates event_json.
    bool pollEvent(std::string& event_json);

    // Execute komorebic command (fire-and-forget)
    static bool RunKomorebic(const std::string& args);

private:
    HANDLE m_pipe = INVALID_HANDLE_VALUE;
    OVERLAPPED m_overlap{};
    char m_buffer[65536];
    bool m_reading = false;

    static constexpr const char* PIPE_NAME = "kspad_komorebi";

    void startRead();
};

} // namespace kspad
