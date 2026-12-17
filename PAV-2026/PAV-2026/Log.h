#pragma once

#include <fstream>
#include <string_view>
#include "Parm.h"
#include "In.h"
#include "Error.h"
#include "LT.h"
#include "IT.h"
#include "PolishNotation.h"

namespace Log
{
    struct LOG
    {
        std::ofstream stream;
    };

    LOG getlog(const std::filesystem::path& logfile);
    void WriteLine(LOG& log, const char* format, ...);
    void WriteStatus(LOG& log, std::string_view text);
    void WriteLog(LOG& log);
    void WriteParm(LOG& log, const Parm::PARM& parm);
    void WriteIn(LOG& log, const In::IN& in);
    void WriteTables(LOG& log, LT::LexTable& lextable, IT::IdTable& idtable);
    void WritePolishNotation(LOG& log, const LT::LexTable& lexemes,
                             const std::vector<PolishNotation::Expression>& expressions);
    void WriteError(LOG& log, const Error::ERROR& error, const char* details = nullptr);
    void Close(LOG& log);
}
