#include "memory/memory.h"
#include "roblox/roblox.h"
#include "globals.h"
#include "gui/UI.h"
#include <iostream>

void setup_console() {
    HWND console = GetConsoleWindow();
    SetWindowPos(console, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    SetConsoleTitleA("brobob");
}

int main() {
    setup_console();

    if (!mem.initialize("RobloxPlayerBeta.exe")) { // Initialize memory, uses ntreadvirtualmemory / ntwritevirtualmemory
        std::println("Failed to init memory");
        std::cin.get();
        return 1;
    }
    if (!roblox::verify_version(mem.process_info.process_handle)) { // Hard coded version check
        std::println("Version mismatch, are you sure you want to continue: (y / n)");
        std::string response;
        std::cin >> response;
        if (response != "Y" || response != "y") {
            std::cin.get();
            return 1;
        }
    }

    roblox::get_datamodel(); // Check if we can get the datamodel
    if (roblox::datamodel.address) {
        globals::roblox_configured = true; // If in the datamodel set our update flag to what it is
    }

    roblox::start_datamodel_thread(); // Start our thread to update datamodel between games

    // OVERLAY BY ADAMHLT
    threads::render_thread = std::thread(UI::Render); // Start our render thread and detatch it
    threads::render_thread.detach();

    std::println("Press insert to open up dex");
    std::cin.get();
	return 0;
}