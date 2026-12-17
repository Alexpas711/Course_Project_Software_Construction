#include <cerrno>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../PAV-2026/Error.h"

namespace
{
    constexpr int StringCapacity = 256;
    constexpr int MinInteger = -32768;
    constexpr int MaxInteger = 32767;

    [[noreturn]] void runtimeError(const char* message)
    {
        std::fprintf(stderr, "PAV-2026: %s\n", message);
        std::exit(EXIT_FAILURE);
    }

    [[noreturn]] void integerResultRangeError(const char* functionName)
    {
        std::fprintf(stderr,
                     "PAV-2026: ошибка времени выполнения %d (%s): Целый результат вне диапазона от %d до %d\n",
                     Error::INTEGER_RANGE, functionName, MinInteger, MaxInteger);
        std::exit(EXIT_FAILURE);
    }

    int readLine(char* buffer)
    {
        std::fflush(stdout);
        int size = 0;
        for (int byte; (byte = std::getchar()) != '\n';)
        {
            if (byte == EOF)
            {
                if (std::ferror(stdin) || size == 0)
                    runtimeError("не удалось прочитать значение");
                break;
            }
            if (byte == 0 || size == StringCapacity - 1)
                runtimeError("недопустимая строка ввода");
            buffer[size++] = static_cast<char>(byte);
        }
        buffer[size] = '\0';
        return size;
    }

    int checkedInteger(long long value, const char* functionName)
    {
        if (value < MinInteger || value > MaxInteger)
            integerResultRangeError(functionName);
        return static_cast<int>(value);
    }
}

extern "C"
{
    int __stdcall Pav_lib_sum(int a, int b)
    {
        return checkedInteger(static_cast<long long>(a) + b, "sum");
    }

    int __stdcall Pav_lib_strcmp(const char* a, const char* b)
    {
        const int order = std::strcmp(a, b);
        return (order > 0) - (order < 0);
    }

    int __stdcall Pav_lib_len(const char* value)
    {
        return static_cast<int>(std::strlen(value));
    }

    int __stdcall Pav_lib_abs(int value)
    {
        return checkedInteger(std::abs(static_cast<long long>(value)), "abs");
    }

    int __stdcall Pav_lib_max(int a, int b)
    {
        return a > b ? a : b;
    }

    int __stdcall Pav_lib_min(int a, int b)
    {
        return a < b ? a : b;
    }

    int __stdcall Pav_lib_ord(int value)
    {
        return value;
    }

    int __stdcall Pav_lib_chr(int value)
    {
        return value & 0xFF;
    }

    int __stdcall Pav_lib_even(int value)
    {
        return value % 2 == 0;
    }

    void __stdcall PavOutInt(int value)
    {
        std::printf("%d\n", value);
    }

    void __stdcall PavOutStr(const char* value)
    {
        std::puts(value);
    }

    void __stdcall PavOutChar(int value)
    {
        std::putchar(value);
        std::putchar('\n');
    }

    void __stdcall PavOutBool(int value)
    {
        std::puts(value ? "yes" : "no");
    }

    int __stdcall PavInInt()
    {
        char buffer[StringCapacity];
        readLine(buffer);
        char* end = nullptr;
        errno = 0;
        const long value = std::strtol(buffer, &end, 10);
        if (end == buffer || errno == ERANGE || value < MinInteger || value > MaxInteger)
            runtimeError("ожидается целое число от -32768 до 32767");
        while (std::isspace(static_cast<unsigned char>(*end)))
            ++end;
        if (*end != '\0')
            runtimeError("ожидается целое число от -32768 до 32767");
        return static_cast<int>(value);
    }

    void __stdcall PavInStr(char* destination)
    {
        readLine(destination);
    }

    int __stdcall PavInChar()
    {
        char buffer[StringCapacity];
        if (readLine(buffer) != 1)
            runtimeError("ожидается один символ");
        return static_cast<unsigned char>(buffer[0]);
    }

    void __stdcall PavCopyString(char* destination, const char* source)
    {
        std::memmove(destination, source, std::strlen(source) + 1);
    }

    [[noreturn]] void __stdcall PavDivisionByZero()
    {
        runtimeError("деление на ноль");
    }
}
