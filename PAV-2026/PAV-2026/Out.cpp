#include "Out.h"
#include "Error.h"

#include <Windows.h>
#undef OUT

namespace Out
{
    namespace
    {
        void WriteBytes(OUT& out, const char* text, int size)
        {
            if (!out.stream.is_open() || !out.stream.write(text, size))
                throw ERROR_THROW(15);
        }
    }

    OUT getout(const std::filesystem::path& outfile)
    {
        OUT out;
        out.stream.open(outfile, std::ios::binary);
        if (!out.stream.is_open())
            throw ERROR_THROW(14);
        return out;
    }

    void Close(OUT& out)
    {
        if (!out.stream.is_open())
            return;

        out.stream.close();
        if (!out.stream)
            throw ERROR_THROW(15);
    }

    void WriteResult(const std::filesystem::path& outfile, const std::string& text)
    {
        const auto destination = std::filesystem::absolute(outfile);
        wchar_t temporary[MAX_PATH];
        if (!GetTempFileNameW(destination.parent_path().c_str(), L"pav", 0, temporary))
            throw ERROR_THROW(14);

        try
        {
            auto out = getout(temporary);
            WriteBytes(out, text.data(), static_cast<int>(text.size()));
            Close(out);
            if (!MoveFileExW(temporary, destination.c_str(), MOVEFILE_REPLACE_EXISTING))
                throw ERROR_THROW(15);
        }
        catch (...)
        {
            DeleteFileW(temporary);
            throw;
        }
    }
}
