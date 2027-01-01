#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <cerrno>
#include <cstring>
#include <spawn.h>
#include <unistd.h>
#include <utility>
#endif
#include <iostream>
#include <string>

int main()
{
#ifdef _WIN32

    constexpr auto arguments = L"/d /s /k \"\"" CODEX_PATH "\" exec --sandbox danger-full-access - < INSTRUCTIONS.md\"";

    const auto result = ShellExecuteW(nullptr, 
        L"open", 
        L"cmd.exe", 
        arguments,
        L"" REVIEW_DIRECTORY, 
        SW_SHOWNORMAL
    );

#endif
    return 1;
}
