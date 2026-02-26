#include "ipc_client.h"
#include "common/types.h"
#include <iostream>
#include <string>
#include <vector>

static void printUsage() {
    std::cerr << "Usage: kspadc <command> [name]\n"
              << "\n"
              << "Commands:\n"
              << "  toggle <name>    Toggle a scratchpad\n"
              << "  show <name>      Show a scratchpad\n"
              << "  hide <name>      Hide a scratchpad\n"
              << "  hide-all         Hide all visible scratchpads\n"
              << "  status <name>    Get status of a scratchpad\n"
              << "  status-all       Get status of all scratchpads\n"
              << "  reload           Reload configuration\n"
              << "  quit             Stop the daemon\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage();
        return 1;
    }

    std::string cmd_str = argv[1];
    kspad::Command cmd;

    if (cmd_str == "toggle") {
        if (argc < 3) { std::cerr << "Error: toggle requires a scratchpad name\n"; return 1; }
        cmd.type = kspad::CommandType::Toggle;
        cmd.scratchpad_name = argv[2];
    } else if (cmd_str == "show") {
        if (argc < 3) { std::cerr << "Error: show requires a scratchpad name\n"; return 1; }
        cmd.type = kspad::CommandType::Show;
        cmd.scratchpad_name = argv[2];
    } else if (cmd_str == "hide") {
        if (argc < 3) { std::cerr << "Error: hide requires a scratchpad name\n"; return 1; }
        cmd.type = kspad::CommandType::Hide;
        cmd.scratchpad_name = argv[2];
    } else if (cmd_str == "hide-all") {
        cmd.type = kspad::CommandType::HideAll;
    } else if (cmd_str == "status") {
        if (argc < 3) { std::cerr << "Error: status requires a scratchpad name\n"; return 1; }
        cmd.type = kspad::CommandType::Status;
        cmd.scratchpad_name = argv[2];
    } else if (cmd_str == "status-all") {
        cmd.type = kspad::CommandType::StatusAll;
    } else if (cmd_str == "reload") {
        cmd.type = kspad::CommandType::Reload;
    } else if (cmd_str == "quit") {
        cmd.type = kspad::CommandType::Quit;
    } else {
        std::cerr << "Error: unknown command '" << cmd_str << "'\n\n";
        printUsage();
        return 1;
    }

    kspad::IpcClient client;
    if (!client.connect()) {
        std::cerr << "Error: cannot connect to kspad daemon (is it running?)\n";
        return 1;
    }

    if (!client.send(cmd)) {
        std::cerr << "Error: failed to send command\n";
        return 1;
    }

    kspad::Response resp;
    if (!client.receive(resp)) {
        std::cerr << "Error: failed to receive response\n";
        return 1;
    }

    if (resp.success) {
        std::cout << resp.message << "\n";
        return 0;
    } else {
        std::cerr << "Error: " << resp.message << "\n";
        return 1;
    }
}
