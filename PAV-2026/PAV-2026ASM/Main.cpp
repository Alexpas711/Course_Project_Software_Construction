#include <Windows.h>
#include <cstdio>
#include <cstdlib>

extern "C" void __stdcall PavMain();

namespace
{
    UINT inputCodePage;
    UINT outputCodePage;

    bool isConsole(DWORD handle)
    {
        DWORD mode;
        return GetConsoleMode(GetStdHandle(handle), &mode) != FALSE;
    }

    void restoreConsoleCodePages()
    {
        std::fflush(stdout);
        std::fflush(stderr);
        if (inputCodePage != 0)
            SetConsoleCP(inputCodePage);
        if (outputCodePage != 0)
            SetConsoleOutputCP(outputCodePage);
    }
}

int main()
{
    constexpr UINT PavCodePage = 1251;
    if (isConsole(STD_INPUT_HANDLE))
        inputCodePage = GetConsoleCP();
    if (isConsole(STD_OUTPUT_HANDLE) || isConsole(STD_ERROR_HANDLE))
        outputCodePage = GetConsoleOutputCP();
    if (std::atexit(restoreConsoleCodePages) == 0)
    {
        if (inputCodePage != 0)
            SetConsoleCP(PavCodePage);
        if (outputCodePage != 0)
            SetConsoleOutputCP(PavCodePage);
    }
    PavMain();
}
