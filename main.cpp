#include "core/Application.h"

#include <filesystem>
#include <iostream>
#include <system_error>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <vector>
#endif

int main() {
#ifdef _WIN32
    // Shortcuts and terminals may start us with a different working directory.
    std::vector<wchar_t> executablePath(32768);
    const DWORD length = GetModuleFileNameW(nullptr, executablePath.data(), static_cast<DWORD>(executablePath.size()));
    if (length == 0 || length >= executablePath.size()) {
        std::cerr << "Failed to locate the executable directory.\n";
        return 1;
    }
    std::error_code error;
    std::filesystem::current_path(std::filesystem::path(executablePath.data()).parent_path(), error);
    if (error) {
        std::cerr << "Failed to select the executable directory: " << error.message() << '\n';
        return 1;
    }
#endif

    Application application;
    return application.run();
}
