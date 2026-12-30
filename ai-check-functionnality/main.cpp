#include <cstdio>
#include <cstdlib>
#include <filesystem>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>

#ifdef _WIN32
bool IsStandardInputTerminal()
{
    return _isatty(_fileno(stdin)) != 0;
}
#else
bool IsStandardInputTerminal()
{
    return isatty(STDIN_FILENO) != 0;
}
#endif

int main(int argc, char* argv[])
{
#ifdef _WIN32
    if (argc == 2 && std::string_view(argv[1]) == "--new-console")
    {
        // Only wait for START. The new console owns the review and its exit status.
        const auto command = "start \"\" \"" + std::string(argv[0]) + "\"";
        const int launchCode = std::system(command.c_str());
        if (launchCode != 0)
            std::cerr << "[!]Cannot start the review console.\n";
        return launchCode;
    }
#endif

    int exitCode = 1;
    std::error_code error;
    std::filesystem::current_path(REVIEW_DIRECTORY, error);
    if (error)
        std::cerr << "[!]Cannot open review directory " << REVIEW_DIRECTORY << ".\n";
    else
    {
        std::cout << "[*]Starting architecture review." << std::endl;
        const std::string command = "\"" CODEX_PATH "\" exec --sandbox danger-full-access - < INSTRUCTIONS.md";
        exitCode = std::system(command.c_str());
        std::cout << (exitCode ? "[!]" : "[*]") << "Review exited with code " << exitCode << ".\n";
    }

    if (IsStandardInputTerminal())
    {
        std::cout << "[*]Press Enter to close the console." << std::flush;
        std::cin.get();
    }
    return exitCode;
}
