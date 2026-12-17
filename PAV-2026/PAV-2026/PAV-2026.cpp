#include "stdafx.h"
#include "MFST.h"
#include "Semantic.h"
#include "PolishNotation.h"
#include "CodeGeneration.h"
#include "Out.h"
#include <memory>

namespace
{
    bool sameFile(const std::filesystem::path& first, const std::filesystem::path& second)
    {
        std::error_code error;
        return _wcsicmp(std::filesystem::absolute(first).lexically_normal().c_str(),
                        std::filesystem::absolute(second).lexically_normal().c_str()) == 0 ||
               std::filesystem::equivalent(first, second, error);
    }
}

int _tmain(int argc, _TCHAR* argv[])
{
    Log::LOG log;
    LT::LexTable lextable;
    IT::IdTable idtable;
    int result = 0;

    try
    {
        const Parm::PARM parm = Parm::getparm(argc, argv);
        if (sameFile(parm.in, parm.log))
            throw ERROR_THROW(7);
        if (sameFile(parm.out, parm.in) || sameFile(parm.out, parm.log))
            throw ERROR_THROW(8);

        log = Log::getlog(parm.log);

        if (sameFile(parm.out, parm.log))
            throw ERROR_THROW(8);
        Log::WriteLog(log);
        Log::WriteParm(log, parm);

        lextable = LT::Create(LT_MAXSIZE);
        idtable = IT::Create(TI_MAXSIZE);

        const In::IN in = In::getin(parm.in);
        const std::unique_ptr<unsigned char[]> text(in.text);
        Log::WriteIn(log, in);
        std::vector<Error::ERROR> errors;
        if (Lexer::Run(lextable, idtable, in, errors))
        {
            LT::Add(lextable, {LEX_END, in.lines, LT_TI_NULLIDX, 0, in.lastcol, ""});
            Log::WriteStatus(log, "Лексический анализ выполнен без ошибок\n");
            Log::WriteTables(log, lextable, idtable);
            MFST::Mfst parser(lextable, idtable);
            if (parser.start(&log.stream))
            {
                Log::WriteStatus(log, "Синтаксический анализ выполнен без ошибок\n");
                parser.printrules(log.stream);
                std::vector<PolishNotation::SourceExpression> expressions;
                if (Semantic::Run(lextable, idtable, parser.tree(), errors, expressions))
                {
                    Log::WriteStatus(log, "Семантический анализ выполнен без ошибок\n");
                    const auto postfix = PolishNotation::Build(lextable, expressions);
                    Log::WriteStatus(log, "ПОЛИЗ построена\n");
                    Log::WritePolishNotation(log, lextable, postfix);
                    Out::WriteResult(parm.out, CodeGeneration::Build(lextable, idtable, parser.tree(), postfix));
                    Log::WriteStatus(log, "Код MASM сформирован\n");
                }
                else
                {
                    for (const auto& error : errors)
                        Log::WriteError(log, error);
                    result = 2;
                }
            }
            else
            {
                Log::WriteError(log, parser.diagnosis().value());
                result = 2;
            }
        }
        else
        {
            for (const auto& error : errors)
                Log::WriteError(log, error);
            result = 2;
        }
        Log::Close(log);
    }
    catch (const Error::ERROR& error)
    {
        Log::WriteError(log, error);
        result = Error::getStage(error.id) == Error::Stage::System ? 1 : 2;
    }
    catch (const std::exception& error)
    {
        Log::WriteError(log, Error::geterror(0), error.what());
        result = 1;
    }

    LT::Delete(lextable);
    IT::Delete(idtable);
    return result;
}
