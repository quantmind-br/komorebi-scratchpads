#include "komorebi.h"
#include "common/logging.h"
#include "common/winapi_helpers.h"
#include <string>

namespace kspad {

KomorebiIntegration::KomorebiIntegration() = default;

KomorebiIntegration::~KomorebiIntegration() {
    shutdown();
}

bool KomorebiIntegration::initialize() {
    m_overlap.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!m_overlap.hEvent) {
        log::error("Failed to create event for Komorebi integration");
        return false;
    }

    // Subscribe to Komorebi events
    if (!RunKomorebic("subscribe-pipe " + std::string(PIPE_NAME))) {
        log::warn("Failed to subscribe to Komorebi events (is Komorebi running?)");
        // Not fatal - we can work without Komorebi events
        CloseHandle(m_overlap.hEvent);
        m_overlap.hEvent = nullptr;
        return false;
    }

    // Open the named pipe that Komorebi will write events to
    std::wstring pipe_path = L"\\\\.\\pipe\\" + Utf8ToWide(PIPE_NAME);

    // Create the pipe as server (Komorebi will connect as client)
    m_pipe = CreateNamedPipeW(
        pipe_path.c_str(),
        PIPE_ACCESS_INBOUND | FILE_FLAG_OVERLAPPED,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT,
        1, 65536, 65536, 0, nullptr
    );

    if (m_pipe == INVALID_HANDLE_VALUE) {
        log::warn("Failed to create Komorebi event pipe: " + std::to_string(GetLastError()));
        CloseHandle(m_overlap.hEvent);
        m_overlap.hEvent = nullptr;
        return false;
    }

    // Start waiting for Komorebi to connect
    ConnectNamedPipe(m_pipe, &m_overlap);

    log::info("Komorebi integration initialized, waiting for events");
    return true;
}

void KomorebiIntegration::shutdown() {
    if (m_pipe != INVALID_HANDLE_VALUE) {
        CancelIo(m_pipe);
        DisconnectNamedPipe(m_pipe);
        CloseHandle(m_pipe);
        m_pipe = INVALID_HANDLE_VALUE;
    }
    if (m_overlap.hEvent) {
        CloseHandle(m_overlap.hEvent);
        m_overlap.hEvent = nullptr;
    }
}

void KomorebiIntegration::startRead() {
    if (m_pipe == INVALID_HANDLE_VALUE) return;

    memset(&m_overlap, 0, sizeof(m_overlap));
    m_overlap.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);

    BOOL result = ReadFile(m_pipe, m_buffer, sizeof(m_buffer) - 1, nullptr, &m_overlap);
    if (!result && GetLastError() == ERROR_IO_PENDING) {
        m_reading = true;
    }
}

bool KomorebiIntegration::pollEvent(std::string& event_json) {
    if (m_pipe == INVALID_HANDLE_VALUE) return false;

    DWORD bytes = 0;
    BOOL result = GetOverlappedResult(m_pipe, &m_overlap, &bytes, FALSE);

    if (!result) {
        DWORD err = GetLastError();
        if (err == ERROR_IO_INCOMPLETE) return false;

        // Pipe disconnected or error
        if (err == ERROR_BROKEN_PIPE || err == ERROR_PIPE_NOT_CONNECTED) {
            log::warn("Komorebi pipe disconnected, attempting reconnect");
            DisconnectNamedPipe(m_pipe);
            ConnectNamedPipe(m_pipe, &m_overlap);
            m_reading = false;
        }
        return false;
    }

    if (!m_reading) {
        // Connection completed, start reading
        m_reading = true;
        startRead();
        return false;
    }

    if (bytes > 0) {
        m_buffer[bytes] = '\0';
        event_json = std::string(m_buffer, bytes);
        startRead(); // Queue next read
        return true;
    }

    return false;
}

bool KomorebiIntegration::RunKomorebic(const std::string& args) {
    std::string cmd = "komorebic.exe " + args;
    std::wstring wcmd = Utf8ToWide(cmd);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi{};
    BOOL result = CreateProcessW(
        nullptr, wcmd.data(),
        nullptr, nullptr, FALSE,
        CREATE_NO_WINDOW,
        nullptr, nullptr,
        &si, &pi
    );

    if (!result) {
        log::warn("Failed to run komorebic: " + cmd);
        return false;
    }

    WaitForSingleObject(pi.hProcess, 5000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

} // namespace kspad
