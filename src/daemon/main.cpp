#include "daemon.h"
#include "common/logging.h"
#include <string>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR lpCmdLine, int) {
    std::string config_path;

    // Parse command line for --config <path>
    std::string cmdline(lpCmdLine);
    auto pos = cmdline.find("--config");
    if (pos != std::string::npos) {
        auto start = cmdline.find_first_not_of(" \t", pos + 8);
        if (start != std::string::npos) {
            auto end = cmdline.find_first_of(" \t", start);
            config_path = cmdline.substr(start, end - start);
        }
    }

    kspad::Daemon daemon;

    if (!daemon.initialize(config_path)) {
        MessageBoxW(nullptr, L"Failed to initialize kspad daemon.\nCheck the log file for details.",
                     L"kspad", MB_OK | MB_ICONERROR);
        return 1;
    }

    daemon.run();
    return 0;
}
