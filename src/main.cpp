#include "core/application.hpp"
#include <iostream>
#include <signal.h>
#include <csignal>

namespace {
void_link::Application* g_app = nullptr;

void signal_handler(int signum) {
    std::cout << "\nReceived signal " << signum << ", shutting down..." << std::endl;
    if (g_app) {
        g_app->stop();
    }
}
}

int main(int argc, char* argv[]) {
    std::string config_path;

    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-c" || arg == "--config") {
            if (i + 1 < argc) {
                config_path = argv[++i];
            }
        } else if (arg == "-h" || arg == "--help") {
            std::cout << "V.O.I.D Link AI Application\n";
            std::cout << "Usage: " << argv[0] << " [options]\n";
            std::cout << "Options:\n";
            std::cout << "  -c, --config <path>  Path to configuration file\n";
            std::cout << "  -h, --help           Show this help\n";
            return 0;
        }
    }

    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // Create and run application
    void_link::Application app(config_path);
    g_app = &app;

    app.set_log_callback([](const std::string& level, const std::string& message) {
        std::cout << "[" << level << "] " << message << std::endl;
    });

    int result = app.run();

    g_app = nullptr;
    return result;
}