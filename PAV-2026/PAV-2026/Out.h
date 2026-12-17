#pragma once

#include <filesystem>
#include <fstream>
#include <string>

namespace Out
{
    struct OUT
    {
        std::ofstream stream;
    };

    OUT getout(const std::filesystem::path& outfile);
    void Close(OUT& out);
    void WriteResult(const std::filesystem::path& outfile, const std::string& text);
}
