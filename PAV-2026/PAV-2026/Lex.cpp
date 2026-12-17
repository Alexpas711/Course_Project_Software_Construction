#include "stdafx.h"
#include "Lex.h"
#include "FST.h"
#include <algorithm>
#include <charconv>
#include <vector>

namespace Lexer
{
    using NODE = FST::NODE;         
    using RELATION  = FST::RELATION;     

#define LOWER(n) RELATION('a',n), RELATION('b',n), RELATION('c',n), RELATION('d',n), RELATION('e',n), RELATION('f',n), RELATION('g',n), \
                 RELATION('h',n), RELATION('i',n), RELATION('j',n), RELATION('k',n), RELATION('l',n), RELATION('m',n), RELATION('n',n), \
                 RELATION('o',n), RELATION('p',n), RELATION('q',n), RELATION('r',n), RELATION('s',n), RELATION('t',n), RELATION('u',n), \
                 RELATION('v',n), RELATION('w',n), RELATION('x',n), RELATION('y',n), RELATION('z',n)                     
#define DIGIT(n) RELATION('0',n), RELATION('1',n), RELATION('2',n), RELATION('3',n), RELATION('4',n), \
                 RELATION('5',n), RELATION('6',n), RELATION('7',n), RELATION('8',n), RELATION('9',n)                     
#define HEXLETTER(n) RELATION('A',n), RELATION('B',n), RELATION('C',n), RELATION('D',n), RELATION('E',n), RELATION('F',n)    

    const FST::FST fstFn("", 3,
        NODE(1, RELATION('f', 1)),
        NODE(1, RELATION('n', 2)),
        NODE()
    );

    const FST::FST fstTp("", 3,
        NODE(1, RELATION('t', 1)),
        NODE(1, RELATION('p', 2)),
        NODE()
    );

    const FST::FST fstRet("", 4,
        NODE(1, RELATION('r', 1)),
        NODE(1, RELATION('e', 2)),
        NODE(1, RELATION('t', 3)),
        NODE()
    );

    const FST::FST fstOut("", 4,
        NODE(1, RELATION('o', 1)),
        NODE(1, RELATION('u', 2)),
        NODE(1, RELATION('t', 3)),
        NODE()
    );

    const FST::FST fstInp("", 4,
        NODE(1, RELATION('i', 1)),
        NODE(1, RELATION('n', 2)),
        NODE(1, RELATION('p', 3)),
        NODE()
    );

    const FST::FST fstLp("", 3,
        NODE(1, RELATION('l', 1)),
        NODE(1, RELATION('p', 2)),
        NODE()
    );

    const FST::FST fstCh("", 3,
        NODE(1, RELATION('c', 1)),
        NODE(1, RELATION('h', 2)),
        NODE()
    );

    const FST::FST fstSw("", 3,
        NODE(1, RELATION('s', 1)),
        NODE(1, RELATION('w', 2)),
        NODE()
    );
 
    const FST::FST fstElse("", 5,
        NODE(1, RELATION('e', 1)),
        NODE(1, RELATION('l', 2)),
        NODE(1, RELATION('s', 3)),
        NODE(1, RELATION('e', 4)),
        NODE()
    );

    const FST::FST fstMain("", 5,
        NODE(1, RELATION('m', 1)),
        NODE(1, RELATION('a', 2)),
        NODE(1, RELATION('i', 3)),
        NODE(1, RELATION('n', 4)),
        NODE()
    );

    const FST::FST fstNot("", 4,
        NODE(1, RELATION('n', 1)),
        NODE(1, RELATION('o', 2)),
        NODE(1, RELATION('t', 3)),
        NODE()
    );

    const FST::FST fstAnd("", 4,
        NODE(1, RELATION('a', 1)),
        NODE(1, RELATION('n', 2)),
        NODE(1, RELATION('d', 3)),
        NODE()
    );

    const FST::FST fstOr("", 3,
        NODE(1, RELATION('o', 1)),
        NODE(1, RELATION('r', 2)),
        NODE()
    );

    const FST::FST fstYes("", 4,
        NODE(1, RELATION('y', 1)),
        NODE(1, RELATION('e', 2)),
        NODE(1, RELATION('s', 3)),
        NODE()
    );
    
    const FST::FST fstNo("", 3,
        NODE(1, RELATION('n', 1)),
        NODE(1, RELATION('o', 2)),
        NODE()
    );

    const FST::FST fstDecimal("", 2,
        NODE(10, DIGIT(1)),
        NODE(10, DIGIT(1))
    );

    const FST::FST fstHex("", 4,
        NODE(1, RELATION('0', 1)),
        NODE(1, RELATION('x', 2)),
        NODE(16, DIGIT(3), HEXLETTER(3)),
        NODE(16, DIGIT(3), HEXLETTER(3))
    );

    const FST::FST fstBinary("", 4,
        NODE(1, RELATION('0', 1)),
        NODE(1, RELATION('b', 2)),
        NODE(2, RELATION('0', 3), RELATION('1', 3)),
        NODE(2, RELATION('0', 3), RELATION('1', 3))
    );

    const FST::FST fstIdentifier("", 2,
        NODE(26, LOWER(1)),
        NODE(37, LOWER(1), DIGIT(1), RELATION('_', 1))
    );

    const FST::FST fstEqual("", 3,
        NODE(1, RELATION('=', 1)),
        NODE(1, RELATION('=', 2)),
        NODE()
    );
   
    const FST::FST fstNotEqual("", 3,
        NODE(1, RELATION('!', 1)),
        NODE(1, RELATION('=', 2)),
        NODE()
    );

    const FST::FST fstLessEqual("", 3,
        NODE(1, RELATION('<', 1)),
        NODE(1, RELATION('=', 2)),
        NODE()
    );

    const FST::FST fstGreaterEqual("", 3,
        NODE(1, RELATION('>', 1)),
        NODE(1, RELATION('=', 2)),
        NODE()
    );


#undef LOWER
#undef DIGIT
#undef HEXLETTER

    bool Check(const char* text, const FST::FST& graph)
    {
        FST::FST fst(text, graph);
        return FST::execute(fst);
    }

    bool Check(const std::string& text, const FST::FST& graph)
    {
        return Check(text.c_str(), graph);
    }

    enum WordKind { W_WORD, W_OPERATOR, W_SYMBOL, W_STRING, W_CHAR, W_INVALID };

    struct Word
    {
        WordKind kind;
        std::string text;
        int line;
        int col;
    };

    bool IsWordChar(unsigned char c)
    {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               (c >= '0' && c <= '9') || c == '_';
    }

    bool IsOperatorChar(unsigned char c)
    {
        return c == '=' || c == '<' || c == '>' || c == '!';
    }

    bool IsControl(unsigned char c)
    {
        return c < 0x20 || c == 0x7F;
    }

    void AddError(std::vector<Error::ERROR>& errors, int id, int line, int col)
    {
        errors.push_back(Error::geterrorin(id, line, col));
    }

    void Split(const In::IN& in, std::vector<Word>& words, std::vector<Error::ERROR>& errors)
    {
        const unsigned char* s = in.text;
        int i = 0;
        int line = 1;
        int col = 1;

        while (i < in.size)
        {
            const unsigned char c = s[i];
            if (in.code[c] == In::IN::I)
            {
                i++;
                col++;
                continue;
            }

            const int start = i;
            WordKind kind = W_SYMBOL;
            switch (c)
            {
            case '\n':
                i++;
                line++;
                col = 1;
                continue;
            case '-':
                if (i + 1 < in.size && s[i + 1] == '-')
                {
                    while (i < in.size && s[i] != '\n')
                    {
                        if (s[i] == 0x98)
                            AddError(errors, 100, line, col);
                        i++;
                        col++;
                    }
                    continue;
                }
                i++;
                break;
            case '=': case '<': case '>': case '!':
                kind = W_OPERATOR;
                do
                    i++;
                while (i < in.size && IsOperatorChar(s[i]));
                break;
            case '"': case '\'':
            {
                kind = c == '"' ? W_STRING : W_CHAR;
                i++;

                if (c == '\'' && i + 1 < in.size && s[i] == '\'' && s[i + 1] == '\'')
                {
                    i += 2;
                    break;
                }

                const int content = i;
                while (i < in.size && s[i] != c && s[i] != '\n')
                {
                    if (s[i] == 0x98)
                        AddError(errors, 100, line, col + i - start);
                    i++;
                }

                int error = 0;
                if (i == in.size || s[i] != c)
                    error = kind == W_STRING ? 101 : 102;
                else
                {
                    const int length = i - content;
                    if (kind == W_CHAR)
                    {
                        if (length == 0)
                            error = 104;
                        else if (length != 1)
                            error = 103;
                    }
                    i++;
                }

                if (error != 0)
                {
                    AddError(errors, error, line, col);
                    kind = W_INVALID;
                }
                break;
            }
            default:
                i++;
                if (IsWordChar(c))
                {
                    kind = W_WORD;
                    while (i < in.size && IsWordChar(s[i]))
                        i++;
                }
                break;
            }

            words.push_back({kind, std::string(reinterpret_cast<const char*>(s + start),
                                              i - start), line, col});
            col += i - start;
        }
    }

    char SymbolLexeme(char c)
    {
        switch (c)
        {
        case '+': case '-': case '*': case '/':
        case '[': case ']': case '(': case ')': case ',': case ';': case ':':
            return c;
        case '#': return LEX_TYPE_INT;
        case '$': return LEX_TYPE_STR;
        case '?': return LEX_TYPE_BOOL;
        case '&': return LEX_TYPE_CHAR;
        default: return 0;
        }
    }

    char OperatorLexeme(const std::string& text)
    {
        if (text.size() == 2)
        {
            if (Check(text, fstEqual))
                return LEX_EQ;
            if (Check(text, fstNotEqual))
                return LEX_NE;
            if (Check(text, fstLessEqual))
                return LEX_LE;
            if (Check(text, fstGreaterEqual))
                return LEX_GE;
            return 0;
        }

        if (text.size() != 1)
            return 0;

        switch (text[0])
        {
        case '=': return LEX_EQUALS;
        case '<': return LEX_LESS;
        case '>': return LEX_GREATER;
        default: return 0;
        }
    }

    IT::IDDATATYPE TypeOf(char lexeme)
    {
        switch (lexeme)
        {
        case LEX_TYPE_INT: return IT::INT;
        case LEX_TYPE_STR: return IT::STR;
        case LEX_TYPE_BOOL: return IT::BOOL;
        case LEX_TYPE_CHAR: return IT::CHAR;
        default: return IT::UNDEF;
        }
    }

    struct Token
    {
        char lex = 0;
        int error = 0;
        IT::IDDATATYPE type = IT::UNDEF;
        IT::Value value;
    };

    struct ClassifiedWord
    {
        Word word;
        Token token;
    };

    char KeywordLexeme(const std::string& text)
    {
        static const struct Keyword
        {
            const FST::FST* automaton;
            char lexeme;
        } keywords[] = {
            { &fstFn, LEX_FUNCTION },
            { &fstTp, LEX_DECLARE },
            { &fstRet, LEX_RETURN },
            { &fstOut, LEX_OUT },
            { &fstInp, LEX_INP },
            { &fstLp, LEX_LOOP },
            { &fstCh, LEX_CHOOSE },
            { &fstSw, LEX_SWITCH },
            { &fstElse, LEX_ELSE },
            { &fstMain, LEX_MAIN },
            { &fstNot, LEX_NOT },
            { &fstAnd, LEX_AND },
            { &fstOr, LEX_OR },
        };
        for (const auto& keyword : keywords)
            if (Check(text, *keyword.automaton))
                return keyword.lexeme;
        return 0;
    }

    int ClassifyWord(const std::string& text, Token& token)
    {
        token.lex = KeywordLexeme(text);
        if (token.lex != 0)
            return 0;

        const bool yes = Check(text, fstYes);
        if (yes || Check(text, fstNo))
        {
            token.lex = LEX_LITERAL;
            token.type = IT::BOOL;
            token.value.vint = yes;
            return 0;
        }

        const bool negative = text.front() == '-';
        const char* const digits = text.c_str() + negative;
        if (*digits >= '0' && *digits <= '9')
        {
            int base = 10;
            int error = 109;
            const FST::FST* fst = &fstDecimal;
            if (digits[0] == '0')
            {
                switch (digits[1])
                {
                case 'x':
                    base = 16;
                    error = 105;
                    fst = &fstHex;
                    break;
                case 'b':
                    base = 2;
                    error = 106;
                    fst = &fstBinary;
                    break;
                case 'X': case 'B': case 'o': case 'O': case 'd': case 'D':
                    return 114;
                default:
                    break;
                }
            }

            if (!Check(digits, *fst))
                return error;

            const char* end = text.data() + text.size();
            const char* first = digits + (base == 10 ? 0 : 2);
            int magnitude = 0;
            const auto parsed = std::from_chars(first, end, magnitude, base);
            const int limit = negative ? TI_INT_MAX + 1 : TI_INT_MAX;
            if (parsed.ec == std::errc::result_out_of_range || magnitude > limit)
                return Error::INTEGER_RANGE;

            token.value.vint = negative ? -magnitude : magnitude;
            token.lex = LEX_LITERAL;
            token.type = IT::INT;
            return 0;
        }

        if (!Check(text, fstIdentifier))
            return 116;
        if (text.size() > ID_MAXSIZE)
            return 107;

        token.lex = LEX_ID;
        return 0;
    }

    bool Touches(const Word& left, const Word& right)
    {
        return left.line == right.line &&
               left.col + static_cast<int>(left.text.size()) == right.col;
    }

    bool AttachedType(const ClassifiedWord& name, const Word& sign)
    {
        const char code = name.token.lex;
        return name.word.kind == W_WORD && Touches(name.word, sign) &&
               (code == LEX_ID || code == LEX_MAIN || code == 0);
    }

    std::vector<ClassifiedWord> Classify(const In::IN& in, std::vector<Word> words)
    {
        std::vector<ClassifiedWord> classified;
        classified.reserve(words.size());
        for (std::size_t i = 0; i < words.size(); i++)
        {
            Word word = std::move(words[i]);
            if (word.text == "-" && i + 1 < words.size())
            {
                const Word& next = words[i + 1];
                const char previous = classified.empty() ? LEX_END : classified.back().token.lex;
              
                if (previous != LEX_ID && previous != LEX_LITERAL && previous != LEX_RIGHTHESIS &&
                    next.kind == W_WORD && next.text.front() >= '0' && next.text.front() <= '9' &&
                    Touches(word, next))
                {
                    word.kind = W_WORD;
                    word.text += next.text;
                    ++i;
                }
            }

            Token token;
            switch (word.kind)
            {
            case W_WORD:
                token.error = ClassifyWord(word.text, token);
                break;
            case W_OPERATOR:
                token.lex = OperatorLexeme(word.text);
                if (!token.lex)
                    token.error = word.text.size() == 1 ? 108 : 118;
                break;
            case W_SYMBOL:
            {
                const auto symbol = static_cast<unsigned char>(word.text[0]);
                if (in.code[symbol] == In::IN::T)
                    token.lex = SymbolLexeme(word.text[0]);
                if (!token.lex)
                    token.error = IsControl(symbol) ? 113 : 100;
                else if (TypeOf(token.lex) != IT::UNDEF &&
                         (classified.empty() ||
                          !AttachedType(classified.back(), word)))
                    token.error = 110;
                break;
            }
            case W_STRING:
                if (word.text.size() - 2 > TI_STR_MAXSIZE)
                {
                    token.error = 112;
                    break;
                }
                token.lex = LEX_LITERAL;
                token.type = IT::STR;
                token.value.vstr = word.text.substr(1, word.text.size() - 2);
                break;
            case W_CHAR:
                token.lex = LEX_LITERAL;
                token.type = IT::CHAR;
                token.value.vint = static_cast<unsigned char>(word.text[1]);
                break;
            case W_INVALID:
                break;
            }
            classified.push_back({std::move(word), std::move(token)});
        }
        return classified;
    }

    bool IsNamePart(const std::vector<ClassifiedWord>& words, std::size_t index)
    {
        const Word& word = words[index].word;
        const Token& token = words[index].token;
        if (word.kind == W_WORD || token.error == 100)
            return true;
        if (word.kind == W_OPERATOR)
            return token.lex != LEX_EQUALS;
        if (TypeOf(token.lex) != IT::UNDEF)
        {
            return index + 1 < words.size() && words[index + 1].word.kind == W_WORD &&
                   Touches(word, words[index + 1].word);
        }
        return token.lex == '+' || token.lex == '-' || token.lex == '*' || token.lex == '/';
    }

    enum class NameContext { Ordinary, Function, Parameter };

    bool StartsWithSign(const Word& word)
    {
        return word.text.front() == '+' || word.text.front() == '-';
    }

    std::size_t FindNameEnd(const std::vector<ClassifiedWord>& words, std::size_t first)
    {
        std::size_t end = first + 1;
        while (end < words.size() && Touches(words[end - 1].word, words[end].word) &&
               IsNamePart(words, end))
            ++end;
        return end;
    }

    int NameError(const ClassifiedWord& start, NameContext context, bool hasMoreParts)
    {
        const char first = start.word.text.front();
        const auto& token = start.token;
        if (first >= '0' && first <= '9')
            return 115;
        if (StartsWithSign(start.word) || hasMoreParts || token.error == 100)
            return 116;
        if (token.error != 0 || token.lex == LEX_ID ||
            (context == NameContext::Function && token.lex == LEX_MAIN))
            return token.error;
        return 117;
    }

    std::size_t CheckName(std::vector<ClassifiedWord>& words, std::size_t first, NameContext context)
    {
        if (first >= words.size())
            return first;

        auto& start = words[first];
        if (context == NameContext::Parameter && start.token.error == 110)
        {
            start.token.error = 0;
            return first;
        }
        if (start.word.kind != W_WORD && start.token.error != 100 && !StartsWithSign(start.word))
            return first;

        const auto end = FindNameEnd(words, first);
        start.token.error = NameError(start, context, end > first + 1);
        for (std::size_t part = first + 1; part < end; ++part)
            words[part].token.error = 0;
        if (start.token.error != 0 && end < words.size() && words[end].token.error == 110 &&
            Touches(words[end - 1].word, words[end].word))
            words[end].token.error = 0;

        return end;
    }

    void CheckNamePositions(std::vector<ClassifiedWord>& words)
    {
        bool inParameters = false;
        for (std::size_t i = 0; i < words.size(); i++)
        {
            const auto& token = words[i].token;
            if (token.error != 0)
                continue;

            switch (token.lex)
            {
            case LEX_DECLARE:
            case LEX_INP:
                CheckName(words, i + 1, NameContext::Ordinary);
                break;
            case LEX_FUNCTION:
            {
                std::size_t next = CheckName(words, i + 1, NameContext::Function);
                if (next < words.size() && TypeOf(words[next].token.lex) != IT::UNDEF)
                    next++;
                inParameters = next < words.size() && words[next].token.lex == LEX_LEFTHESIS;
                if (inParameters)
                    CheckName(words, next + 1, NameContext::Parameter);
                break;
            }
            case LEX_COMMA:
                if (inParameters)
                    CheckName(words, i + 1, NameContext::Parameter);
                break;
            case LEX_RIGHTHESIS:
            case LEX_LEFTBRACKET:
            case LEX_RIGHTBRACKET:
                inParameters = false;
                break;
            }
        }
    }

    int AddLiteral(IT::IdTable& it, const Token& token, const Word& word, int index)
    {
        const int found = IT::FindLiteral(it, word.text);
        if (found != TI_NULLIDX)
            return found;

        IT::Entry entry;
        entry.id = word.text;
        entry.idtype = IT::L;
        entry.iddatatype = token.type;
        entry.value = token.value;
        entry.idxfirstLE = index;
        IT::Add(it, entry, word.line, word.col);
        return it.size - 1;
    }

    void RegisterLibrary(IT::IdTable& it)
    {
        struct LibFunction
        {
            const char* name;
            IT::IDDATATYPE result;
            std::vector<IT::IDDATATYPE> params;
        };
        const LibFunction library[] =
        {
            { "sum",    IT::INT,  { IT::INT,  IT::INT } },
            { "strcmp", IT::INT,  { IT::STR,  IT::STR } },
            { "len",    IT::INT,  { IT::STR } },
            { "abs",    IT::INT,  { IT::INT } },
            { "max",    IT::INT,  { IT::INT,  IT::INT } },
            { "min",    IT::INT,  { IT::INT,  IT::INT } },
            { "ord",    IT::INT,  { IT::CHAR } },
            { "chr",    IT::CHAR, { IT::INT } },
            { "even",   IT::BOOL, { IT::INT } }
        };
        for (const LibFunction& f : library)
        {
            IT::Entry e;
            e.id = f.name;
            e.idtype = IT::F;
            e.iddatatype = f.result;
            e.params = f.params;
            e.isLib = true;
            IT::Add(it, e);
        }
    }
    namespace
    {
        char CodeAt(const LT::LexTable& lt, int index)
        {
            return index < lt.size ? lt.table[index].lexema : 0;
        }

        int ReadHeader(const LT::LexTable& lt, int name, IT::Entry& entry, std::vector<int>& parameters)
        {
            if (CodeAt(lt, name) != LEX_ID && CodeAt(lt, name) != LEX_MAIN)
                return -1;

            int i = name + 1;
            entry.iddatatype = TypeOf(CodeAt(lt, i));
            entry.isProcedure = entry.iddatatype == IT::UNDEF;
            if (!entry.isProcedure)
                i++;
            if (CodeAt(lt, i++) != LEX_LEFTHESIS)
                return -1;

            if (CodeAt(lt, i) != LEX_RIGHTHESIS)
            {
                for (;;)
                {
                    const auto type = TypeOf(CodeAt(lt, i + 1));
                    if (CodeAt(lt, i) != LEX_ID || type == IT::UNDEF)
                        return -1;
                    parameters.push_back(i);
                    entry.params.push_back(type);
                    i += 2;
                    if (CodeAt(lt, i) != LEX_COMMA)
                        break;
                    i++;
                }
            }

            if (CodeAt(lt, i) != LEX_RIGHTHESIS || CodeAt(lt, i + 1) != LEX_LEFTBRACKET)
                return -1;
            return i + 1;
        }

        void Declare(LT::Entry& token, IT::IdTable& it, int index, int scope,
                     IT::IDTYPE kind, IT::IDDATATYPE type)
        {
            IT::Entry entry;
            entry.id = token.text;
            entry.idtype = kind;
            entry.iddatatype = type;
            entry.idxfirstLE = index;
            entry.scope = it.table[scope].id;
            entry.scopeFunction = scope;
            IT::Add(it, entry, token.sn, token.col);
            token.idxTi = it.size - 1;
        }

        int RecordFunction(LT::LexTable& lt, IT::IdTable& it, int nameIndex)
        {
            IT::Entry function;
            std::vector<int> parameters;
            const int body = ReadHeader(lt, nameIndex, function, parameters);
            if (body < 0)
                return -1;

            const LT::Entry& name = lt.table[nameIndex];
            function.id = name.text;
            function.idtype = IT::F;
            function.idxfirstLE = nameIndex;
            IT::Add(it, function, name.sn, name.col);
            const int scope = it.size - 1;
            lt.table[nameIndex].idxTi = scope;
            for (int j = nameIndex + 1; j <= body; j++)
                lt.table[j].scope = scope;
            for (std::size_t j = 0; j < parameters.size(); j++)
                Declare(lt.table[parameters[j]], it, parameters[j], scope, IT::P,
                        function.params[j]);

            return body;
        }
    }

    void RecordDeclarations(LT::LexTable& lt, IT::IdTable& it)
    {
        int scope = TI_NULLIDX;
        int depth = 0;
        for (int i = 0; i < lt.size; i++)
        {
            LT::Entry& token = lt.table[i];
            token.scope = scope;
            switch (token.lexema)
            {
            case LEX_FUNCTION:
                if (depth != 0)
                    break;
                if (const int body = RecordFunction(lt, it, i + 1); body >= 0)
                {
                    scope = lt.table[i + 1].idxTi;
                    i = body;
                    depth = 1;
                }
                break;
            case LEX_LEFTBRACKET:
                depth++;
                break;
            case LEX_RIGHTBRACKET:
                if (depth > 0 && --depth == 0)
                    scope = TI_NULLIDX;
                break;
            case LEX_ID:
                if (scope != TI_NULLIDX && i > 0 && CodeAt(lt, i - 1) == LEX_DECLARE)
                {
                    const auto type = TypeOf(CodeAt(lt, i + 1));
                    if (type != IT::UNDEF)
                        Declare(token, it, i, scope, IT::V, type);
                }
                break;
            }
        }
    }

    bool Run(LT::LexTable& lt, IT::IdTable& it, const In::IN& in, std::vector<Error::ERROR>& errors)
    {
        const auto errorsBefore = errors.size();
        std::vector<Word> words;
        Split(in, words, errors);
        auto classified = Classify(in, std::move(words));
        CheckNamePositions(classified);
        for (const auto& item : classified)
        {
            if (item.token.error != 0)
                AddError(errors, item.token.error, item.word.line, item.word.col);
        }
        if (errors.size() != errorsBefore)
        {
            std::stable_sort(errors.begin() + errorsBefore, errors.end(),
                [](const Error::ERROR& a, const Error::ERROR& b)
                {
                    return a.inext.line != b.inext.line ? a.inext.line < b.inext.line
                                                       : a.inext.col < b.inext.col;
                });
            return false;
        }

        RegisterLibrary(it);
        for (const auto& item : classified)
        {
            const auto& word = item.word;
            const auto& token = item.token;
            const int idx = token.lex == LEX_LITERAL ? AddLiteral(it, token, word, lt.size)
                                                     : LT_TI_NULLIDX;
            LT::Add(lt, {token.lex, word.line, idx, 0, word.col, word.text});
        }
        RecordDeclarations(lt, it);
        return true;
    }
}
