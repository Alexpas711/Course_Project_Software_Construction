#include "stdafx.h"
#include "In.h"
#include "Error.h"
#include <cstdio>
#include <share.h>
#include <memory>

namespace In
{
    IN getin(const std::filesystem::path& infile)
    {
        const std::unique_ptr<std::FILE, decltype(&std::fclose)> file(
            _wfsopen(infile.c_str(), L"rb", _SH_DENYNO), &std::fclose);
        if (!file)
            throw ERROR_THROW(12);

        IN in{};
        in.lines = 1;
        in.lastcol = 1;
        auto text = std::make_unique<unsigned char[]>(IN_MAX_LEN_TEXT + 1);

        int byte;
        for (int bytesRead = 0; (byte = std::fgetc(file.get())) != EOF; ++bytesRead)
        {
            if (bytesRead == IN_MAX_LEN_TEXT)
                throw ERROR_THROW(19);

            switch (byte)
            {
            case '\r':
            {
                const int next = std::fgetc(file.get());
                if (next != EOF && std::ungetc(next, file.get()) == EOF)
                    throw ERROR_THROW(20);
                if (next == IN_CODE_ENDL)
                {
                    in.ignore++;
                    continue;
                }
                byte = IN_CODE_ENDL;
                [[fallthrough]];
            }
            case IN_CODE_ENDL:
                in.lines++;
                in.lastcol = 1;
                break;
            default:
                in.lastcol++;
                break;
            }

            text[in.size++] = static_cast<unsigned char>(byte);
        }

        if (std::ferror(file.get()))
            throw ERROR_THROW(20);

        text[in.size] = 0;
        in.text = text.release();
        return in;
    }
}
