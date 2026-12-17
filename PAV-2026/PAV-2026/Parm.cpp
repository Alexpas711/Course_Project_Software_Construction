#include "stdafx.h"
#include "Parm.h"
#include "Error.h"

namespace Parm
{
    namespace
    {
        void CopyPath(wchar_t (&destination)[PARM_MAX_SIZE], std::wstring_view path)
        {
            if (path.size() >= PARM_MAX_SIZE)
                throw ERROR_THROW(11);

            std::wmemcpy(destination, path.data(), path.size());
            destination[path.size()] = L'\0';
        }

        void SetDefaultPath(wchar_t (&destination)[PARM_MAX_SIZE], const wchar_t* input,
                            const wchar_t* extension)
        {
            std::filesystem::path path(input);
            path.replace_extension(extension);
            CopyPath(destination, path.native());
        }
    }

    PARM getparm(int argc, wchar_t* argv[])
    {
        PARM parm;

        bool parm_in_find = false,
            parm_out_find = false,
            parm_log_find = false;

        for (int i = 1; i < argc; i++)
        {
            const std::wstring_view argument(argv[i]);
            if (argument.size() >= PARM_MAX_SIZE)
                throw ERROR_THROW(11);

            const auto colon = argument.find(L':');
            if (colon == std::wstring_view::npos || colon <= 1 ||
                argument.front() != L'-' || colon + 1 == argument.size())
                throw ERROR_THROW(21);

            const auto key = argument.substr(0, colon + 1);
            const auto path = argument.substr(colon + 1);
            if (key == PARM_IN && !parm_in_find)
            {
                CopyPath(parm.in, path);
                parm_in_find = true;
            }
            else if (key == PARM_OUT && !parm_out_find)
            {
                CopyPath(parm.out, path);
                parm_out_find = true;
            }
            else if (key == PARM_LOG && !parm_log_find)
            {
                CopyPath(parm.log, path);
                parm_log_find = true;
            }
            else
            {
                throw ERROR_THROW(22);
            }
        }

        if (!parm_in_find)
            throw ERROR_THROW(10);

        if (!parm_out_find)
            SetDefaultPath(parm.out, parm.in, PARM_OUT_DEFAULT_EXT);

        if (!parm_log_find)
            SetDefaultPath(parm.log, parm.in, PARM_LOG_DEFAULT_EXT);

        return parm;
    }
}
