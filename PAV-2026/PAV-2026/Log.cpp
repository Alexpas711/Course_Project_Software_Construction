#include "stdafx.h"
#include "Log.h"

#include <Windows.h>

#undef ERROR
#undef IN
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace Log
{
    namespace
    {
        std::string toUtf8(std::wstring_view text)
        {
            if (text.empty())
                return {};

            const int length = static_cast<int>(text.size());
            const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), length, nullptr, 0,
                                                nullptr, nullptr);
            std::string result(size, '\0');
            if (size != 0)
                WideCharToMultiByte(CP_UTF8, 0, text.data(), length, result.data(), size,
                                    nullptr, nullptr);
            return result;
        }

        std::wstring fromMultibyte(std::string_view text, unsigned int codePage)
        {
            if (text.empty())
                return {};

            const int length = static_cast<int>(text.size());
            const int size = MultiByteToWideChar(codePage, 0, text.data(), length, nullptr, 0);
            std::wstring result(size, L'\0');
            if (size != 0)
                MultiByteToWideChar(codePage, 0, text.data(), length, result.data(), size);
            return result;
        }

        void writeText(std::ostream& stream, std::string_view text, char quote = '"')
        {
            const char hex[] = "0123456789ABCDEF";
            stream << quote;
           
            for (unsigned char byte : toUtf8(fromMultibyte(text, 1251)))
            {
                if (byte < 32 || byte == 127)
                    stream << "\\x" << hex[byte >> 4] << hex[byte & 15];
                else
                {
                    if (byte == quote || byte == '\\')
                        stream << '\\';
                    stream << static_cast<char>(byte);
                }
            }
            stream << quote;
        }

        void writeExpressionLexeme(std::ostream& stream, const LT::Entry& token)
        {
            const std::string_view text = token.text;
            if (token.lexema == LEX_LITERAL && text.size() >= 2 &&
                (text.front() == '"' || text.front() == '\''))
                writeText(stream, text.substr(1, text.size() - 2), text.front());
            else
                stream << text;
        }

        void writeLexemeLine(std::ostream& stream, int line, int& currentLine)
        {
            if (line == currentLine)
                return;
            currentLine = line;
            stream << '\n' << std::setw(2) << std::setfill('0') << line
                   << std::setfill(' ') << ' ';
        }

        void writePolishTable(std::ostream& stream, const LT::LexTable& lexemes,
                              const std::vector<PolishNotation::Expression>& expressions)
        {
            stream << "\n=== ТАБЛИЦА ЛЕКСЕМ ПОСЛЕ ПРЕОБРАЗОВАНИЯ В ПОЛИЗ ===";
            int currentLine = -1;
            std::size_t nextExpression = 0;
            for (int i = 0; i < lexemes.size;)
            {
                const auto& lexeme = lexemes.table[i];
                if (lexeme.lexema == LEX_END)
                    break;
                writeLexemeLine(stream, lexeme.sn, currentLine);

                if (nextExpression == expressions.size() || expressions[nextExpression].source.first != i)
                {
                    stream << lexeme.lexema;
                    ++i;
                    continue;
                }

                const auto& expression = expressions[nextExpression++];
                const auto writeSlot = [&](const auto& value)
                {
                    writeLexemeLine(stream, lexemes.table[i].sn, currentLine);
                    stream << value;
                    ++i;
                };
                for (const auto& token : expression.tokens)
                {
                    const char code = lexemes.table[token.lexemeIndex].lexema;
                    if (token.kind == PolishNotation::Kind::Call)
                        writeSlot(std::string(1, LEX_AT) + std::to_string(token.argumentCount));
                    if (token.kind == PolishNotation::Kind::Unary && code == LEX_MINUS)
                        writeSlot("neg");
                    else
                        writeSlot(code);
                }

                int end = expression.source.end;
                if (end < lexemes.size && lexemes.table[end].lexema == LEX_SEMICOLON)
                {
                    writeSlot(LEX_SEMICOLON);
                    ++end;
                }
                while (i < end)
                    writeSlot(LEX_FILL);
            }
            stream << '\n';
        }

        const char* typeName(const IT::Entry& entry)
        {
            if (entry.idtype == IT::F && entry.isProcedure)
                return "PROC";

            switch (entry.iddatatype)
            {
            case IT::INT: return "INT";
            case IT::STR: return "STR";
            case IT::BOOL: return "BOOL";
            case IT::CHAR: return "CHAR";
            default: return "-";
            }
        }

        char kindCode(IT::IDTYPE kind)
        {
            switch (kind)
            {
            case IT::V: return 'V';
            case IT::F: return 'F';
            case IT::P: return 'P';
            case IT::L: return 'L';
            default: return '-';
            }
        }

        void writeValue(std::ostream& stream, const IT::Entry& entry)
        {
            switch (entry.iddatatype)
            {
            case IT::INT:
                stream << entry.value.vint;
                break;
            case IT::BOOL:
                stream << (entry.value.vint ? "yes" : "no");
                break;
            case IT::CHAR:
            {
                const char value = static_cast<char>(entry.value.vint);
                writeText(stream, {&value, 1}, '\'');
                break;
            }
            case IT::STR:
                writeText(stream, entry.value.vstr);
                break;
            default:
                stream << '-';
            }
        }

        const wchar_t* stageName(Error::Stage stage)
        {
            switch (stage)
            {
            case Error::Stage::System: return L"Системная ошибка";
            case Error::Stage::Lexical: return L"Лексическая ошибка";
            case Error::Stage::Syntax: return L"Синтаксическая ошибка";
            case Error::Stage::Semantic: return L"Семантическая ошибка";
            }
            return L"Ошибка";
        }

        void writeConsole(std::string_view text, DWORD handle, std::ostream& redirected)
        {
            const HANDLE output = GetStdHandle(handle);
            DWORD mode;
            if (!GetConsoleMode(output, &mode))
            {
                redirected << text;
                return;
            }

        
            std::wstring consoleText;
            for (wchar_t ch : fromMultibyte(text, CP_UTF8))
            {
                if (ch == L'\n')
                    consoleText += L'\r';
                consoleText += ch;
            }

            
            std::size_t offset = 0;
            while (offset < consoleText.size())
            {
                const std::size_t remaining = consoleText.size() - offset;
                const DWORD count = static_cast<DWORD>(remaining > 8192 ? 8192 : remaining);
                DWORD written = 0;
                if (!WriteConsoleW(output, consoleText.data() + offset, count, &written, nullptr) ||
                    written == 0)
                    break;
                offset += written;
            }
        }
    }

    LOG getlog(const std::filesystem::path& logfile)
    {
        LOG temp;
        temp.stream.open(logfile);
        if (!temp.stream.is_open())
            throw ERROR_THROW(13);

        temp.stream << "\xEF\xBB\xBF";
        return temp;
    }

    void WriteLine(LOG& log, const char* c, ...)
    {
        if (log.stream.is_open())
        {
            char buffer[1024];
            va_list args;
            va_start(args, c);
            const int len = std::vsnprintf(buffer, sizeof(buffer), c, args);
            va_end(args);
            if (len < 0 || static_cast<std::size_t>(len) >= sizeof(buffer))
                throw ERROR_THROW(6);
            log.stream << buffer;
        }
    }

    void WriteStatus(LOG& log, std::string_view text)
    {
        log.stream << '\n' << text;
        writeConsole(text, STD_OUTPUT_HANDLE, std::cout);
    }

    void WriteLog(LOG& log)
    {
        const std::time_t rawtime = std::time(nullptr);
        std::tm timeinfo{};
        char buffer[100]{};

        log.stream << "Протокол PAV-2026\n";
        if (localtime_s(&timeinfo, &rawtime) == 0 &&
            std::strftime(buffer, sizeof(buffer), "%d.%m.%Y %H:%M:%S", &timeinfo) != 0)
            log.stream << "Сформирован: " << buffer << '\n';
    }

    void WriteParm(LOG& log, const Parm::PARM& parm)
    {
        log.stream << "-----Параметры-----\n"
                   << "-in:\t" << toUtf8(parm.in) << '\n'
                   << "-log:\t" << toUtf8(parm.log) << '\n'
                   << "-out:\t" << toUtf8(parm.out) << '\n';
    }

    void WriteIn(LOG& log, const In::IN& in)
    {
        log.stream << "-----Исходные данные-----\n"
                   << "Количество байтов: " << in.size << '\n'
                   << "Проигнорировано: " << in.ignore << '\n'
                   << "Количество строк: " << in.lines << '\n';
    }

    void WriteError(LOG& log, const Error::ERROR& error, const char* details)
    {
        std::wostringstream message;
        message << stageName(Error::getStage(error.id)) << L' ' << error.id;
        if (error.inext.line != -1)
            message << L" (" << error.inext.line << L':' << error.inext.col << L')';
        message << L": " << fromMultibyte(error.message, CP_UTF8);
        if (details != nullptr)
            message << L" (" << fromMultibyte(details, CP_UTF8) << L')';
        message << L'\n';

        const std::string text = toUtf8(message.str());
        if (log.stream.is_open())
            log.stream << text;
        writeConsole(text, STD_ERROR_HANDLE, std::cerr);
    }

    void Close(LOG& log)
    {
        if (!log.stream.is_open())
            return;
        log.stream.close();
        if (!log.stream)
            throw ERROR_THROW(6);
    }

    void WritePolishNotation(LOG& log, const LT::LexTable& lexemes,
                             const std::vector<PolishNotation::Expression>& expressions)
    {
        std::ostringstream stream;
        stream << "\n=== ПОЛИЗ ===\n";
        if (expressions.empty())
            stream << "Выражений для преобразования нет.\n";

        for (const auto& expression : expressions)
        {
            const auto& source = expression.source;
            const auto& first = lexemes.table[source.first];
            stream << '[' << first.sn << ':' << first.col << ']';
            for (int i = source.first; i < source.end; ++i)
            {
                stream << ' ';
                writeExpressionLexeme(stream, lexemes.table[i]);
            }

            stream << "\nПОЛИЗ";
            for (const auto& token : expression.tokens)
            {
                const auto& lexeme = lexemes.table[token.lexemeIndex];
                stream << ' ';
                if (token.kind == PolishNotation::Kind::Call)
                    stream << '@' << token.argumentCount << ' ';
                if (token.kind == PolishNotation::Kind::Unary && lexeme.lexema == LEX_MINUS)
                    stream << "neg";
                else
                    writeExpressionLexeme(stream, lexeme);
            }
            stream << '\n';
        }
        writePolishTable(stream, lexemes, expressions);
        log.stream << stream.str();
    }

    void WriteTables(LOG& log, LT::LexTable& lextable, IT::IdTable& idtable)
    {
        std::ostringstream stream;
        stream << "\n=== ТАБЛИЦА ЛЕКСЕМ ===";
        int currentLine = -1;
        for (int i = 0; i < lextable.size; i++)
        {
            const LT::Entry& token = lextable.table[i];
            if (token.lexema == LEX_END)
                continue;
            writeLexemeLine(stream, token.sn, currentLine);
            stream << token.lexema;
        }
        stream << '\n';

        stream << "\n=== ТАБЛИЦА ИДЕНТИФИКАТОРОВ ===\n";
        const int indexWidth = idtable.size > 100
            ? static_cast<int>(std::to_string(idtable.size - 1).size()) : 2;
        const int ltWidth = static_cast<int>(
            std::to_string(lextable.size > 0 ? lextable.size - 1 : 0).size());
        int literalNumber = 0;
        for (int i = 0; i < idtable.size; i++)
        {
            const IT::Entry& entry = idtable.table[i];
            const std::string name = entry.idtype == IT::L
                ? "L" + std::to_string(++literalNumber) : entry.id;

            stream << std::setw(indexWidth) << i << ": " << std::setw(ID_MAXSIZE) << name
                   << " | " << std::left << std::setw(4) << typeName(entry) << std::right
                   << " | " << kindCode(entry.idtype) << " | LT_idx: " << std::setw(ltWidth);
            if (entry.idxfirstLE == TI_NULLIDX)
                stream << '-';
            else
                stream << entry.idxfirstLE;
            stream << " | Val: ";
            writeValue(stream, entry);
            stream << '\n';
        }

        log.stream << stream.str();
    }
}
