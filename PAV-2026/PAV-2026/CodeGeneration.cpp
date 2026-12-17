#include "CodeGeneration.h"

#include <sstream>
#include <stdexcept>
#include <utility>

namespace CodeGeneration
{
    namespace
    {
        constexpr int WordSize = 4;
        constexpr int StringSize = TI_STR_MAXSIZE + 1;
        constexpr int FirstArgument = 8;
        constexpr int StackPage = 4096;

        struct Context
        {
            const LT::LexTable& lexemes;
            const IT::IdTable& identifiers;
            const std::vector<MFST::Node>& tree;
            std::vector<const PolishNotation::Expression*> values;
            std::vector<int> offsets;
            std::ostringstream code{};
            int nextLabel = 0;
            std::string returnLabel{};
        };

        const MFST::Node* findChild(const Context& ctx, const MFST::Node& node, GRBALPHABET symbol)
        {
            for (const auto index : node.children)
                if (ctx.tree[index].symbol == symbol)
                    return &ctx.tree[index];
            return nullptr;
        }

        const MFST::Node& child(const Context& ctx, const MFST::Node& node, GRBALPHABET symbol)
        {
            if (const auto* part = findChild(ctx, node, symbol))
                return *part;
            throw std::logic_error("Генерация кода: отсутствует необходимый узел дерева разбора");
        }

        const LT::Entry& firstToken(const Context& ctx, const MFST::Node& node)
        {
            return ctx.lexemes.table[ctx.tree[node.children.front()].lexemeIndex];
        }

        const PolishNotation::Expression& value(const Context& ctx, int first)
        {
            if (const auto* expression = ctx.values.at(first))
                return *expression;
            throw std::logic_error("Генерация кода: отсутствует проверенное выражение");
        }

        const PolishNotation::Expression& value(const Context& ctx, const MFST::Node& statement)
        {
            const auto& expression = child(ctx, statement, -'E');
            return value(ctx, ctx.tree[expression.children.front()].lexemeIndex);
        }

        const IT::Entry& identifier(const Context& ctx, int index)
        {
            if (index < 0 || index >= ctx.identifiers.size)
                throw std::logic_error("Генерация кода: идентификатор не связан с объявлением");
            return ctx.identifiers.table[index];
        }

        std::string functionName(const Context& ctx, int index)
        {
            const auto& entry = identifier(ctx, index);
            if (entry.isLib)
                return "Pav_lib_" + entry.id;
            if (entry.id == "main")
                return "PavMain";
            return "pav_fn_" + entry.id;
        }

        std::string literalName(int index)
        {
            return "pav_string_" + std::to_string(index);
        }

        std::string slot(int offset)
        {
            if (offset < 0)
                return "[ebp - " + std::to_string(-offset) + "]";
            return "p" + std::to_string((offset - FirstArgument) / WordSize);
        }

        std::string label(Context& ctx)
        {
            return "pav_L" + std::to_string(ctx.nextLabel++);
        }

        void writeLabel(Context& ctx, const std::string& name)
        {
            ctx.code << name << ":\n";
        }

        void writeHeader(Context& ctx)
        {
            ctx.code << ".586P\n.model flat, stdcall\n"
                    "OPTION CASEMAP:NONE\nOPTION PROLOGUE:NONE\nOPTION EPILOGUE:NONE\n\n"
                    "PavOutInt PROTO :DWORD\nPavOutStr PROTO :DWORD\n"
                    "PavOutChar PROTO :DWORD\nPavOutBool PROTO :DWORD\n"
                    "PavInInt PROTO\nPavInStr PROTO :DWORD\nPavInChar PROTO\n"
                    "PavCopyString PROTO :DWORD, :DWORD\nPavDivisionByZero PROTO\n";
            for (int i = 0; i < ctx.identifiers.size; ++i)
            {
                const auto& entry = ctx.identifiers.table[i];
                if (entry.idtype != IT::F)
                    continue;
                ctx.code << functionName(ctx, i) << " PROTO";
                for (std::size_t parameter = 0; parameter < entry.params.size(); ++parameter)
                    ctx.code << (parameter == 0 ? " :DWORD" : ", :DWORD");
                ctx.code << '\n';
            }
            ctx.code << "PUBLIC PavMain\n\n";
        }

        void writeConstants(Context& ctx)
        {
            ctx.code << ".const\n";
            for (int i = 0; i < ctx.identifiers.size; ++i)
            {
                const auto& entry = ctx.identifiers.table[i];
                if (entry.idtype != IT::L || entry.iddatatype != IT::STR)
                    continue;
                const auto& bytes = entry.value.vstr;
                ctx.code << literalName(i);
                for (std::size_t byte = 0; byte <= bytes.size(); ++byte)
                {
                    if (byte == 0)
                        ctx.code << " BYTE ";
                    else if (byte % 24 == 0)
                        ctx.code << "\n    BYTE ";
                    else
                        ctx.code << ", ";
                    const auto value = byte == bytes.size() ? 0 : static_cast<unsigned char>(bytes[byte]);
                    ctx.code << value;
                }
                ctx.code << '\n';
            }
            ctx.code << '\n';
        }

        int storageSize(IT::IDDATATYPE type)
        {
            if (type == IT::STR)
                return StringSize;
            return type == IT::INT ? 2 : 1;
        }

        void copyString(Context& ctx, int destination)
        {
            ctx.code << "    lea eax, " << slot(destination) << "\n    push eax\n"
                    "    call PavCopyString\n";
        }

        void pushOperand(Context& ctx, int index)
        {
            const auto& entry = identifier(ctx, index);
            if (entry.idtype == IT::L)
            {
                if (entry.iddatatype == IT::STR)
                    ctx.code << "    push OFFSET " << literalName(index) << '\n';
                else
                    ctx.code << "    push " << entry.value.vint << '\n';
                return;
            }

            const auto address = slot(ctx.offsets[index]);
            switch (entry.iddatatype)
            {
            case IT::INT: ctx.code << "    movsx eax, WORD PTR " << address << '\n'; break;
            case IT::STR: ctx.code << "    lea eax, " << address << '\n'; break;
            case IT::BOOL: case IT::CHAR:
                ctx.code << "    movzx eax, BYTE PTR " << address << '\n';
                break;
            default: throw std::logic_error("Генерация кода: недопустимый тип операнда");
            }
            ctx.code << "    push eax\n";
        }

        void normalize(Context& ctx, IT::IDDATATYPE type)
        {
            if (type == IT::INT)
                ctx.code << "    movsx eax, ax\n";
            else if (type == IT::CHAR || type == IT::BOOL)
                ctx.code << "    movzx eax, al\n";
        }

        void writeCall(Context& ctx, int index, int count)
        {
            
            for (int left = 0; left < count / 2; ++left)
            {
                const int first = left * WordSize;
                const int last = (count - 1 - left) * WordSize;
                ctx.code << "    mov eax, DWORD PTR [esp + " << first << "]\n"
                     << "    mov edx, DWORD PTR [esp + " << last << "]\n"
                     << "    mov DWORD PTR [esp + " << first << "], edx\n"
                     << "    mov DWORD PTR [esp + " << last << "], eax\n";
            }
            ctx.code << "    call " << functionName(ctx, index) << '\n';
            const auto& function = identifier(ctx, index);
            if (!function.isProcedure)
            {
                normalize(ctx, function.iddatatype);
                ctx.code << "    push eax\n";
            }
        }

        void writeComparison(Context& ctx, char operation)
        {
            const char* condition;
            switch (operation)
            {
            case LEX_EQ: condition = "sete"; break;
            case LEX_NE: condition = "setne"; break;
            case LEX_LESS: condition = "setl"; break;
            case LEX_GREATER: condition = "setg"; break;
            case LEX_LE: condition = "setle"; break;
            case LEX_GE: condition = "setge"; break;
            default: throw std::logic_error("Генерация кода: недопустимая операция сравнения");
            }
            ctx.code << "    cmp eax, ecx\n    " << condition << " al\n"
                    "    movzx eax, al\n    push eax\n";
        }

        void writeBinary(Context& ctx, char operation)
        {
            ctx.code << "    pop ecx\n    pop eax\n";
            switch (operation)
            {
            case LEX_PLUS: ctx.code << "    add eax, ecx\n"; break;
            case LEX_MINUS: ctx.code << "    sub eax, ecx\n"; break;
            case LEX_STAR: ctx.code << "    imul eax, ecx\n"; break;
            case LEX_DIRSLASH:
            {
                const auto nonzero = label(ctx);
                ctx.code << "    test ecx, ecx\n    jnz " << nonzero << "\n    call PavDivisionByZero\n";
                writeLabel(ctx, nonzero);
                ctx.code << "    cdq\n    idiv ecx\n";
                break;
            }
            case LEX_AND: ctx.code << "    and eax, ecx\n    push eax\n"; return;
            case LEX_OR: ctx.code << "    or eax, ecx\n    push eax\n"; return;
            default:
                writeComparison(ctx, operation);
                return;
            }
            normalize(ctx, IT::INT);
            ctx.code << "    push eax\n";
        }

        void writeValue(Context& ctx, const PolishNotation::Expression& expression)
        {
            for (const auto& token : expression.tokens)
            {
                const auto& lexeme = ctx.lexemes.table[token.lexemeIndex];
                switch (token.kind)
                {
                case PolishNotation::Kind::Operand: pushOperand(ctx, lexeme.idxTi); break;
                case PolishNotation::Kind::Call: writeCall(ctx, lexeme.idxTi, token.argumentCount); break;
                case PolishNotation::Kind::Binary: writeBinary(ctx, lexeme.lexema); break;
                case PolishNotation::Kind::Unary:
                    ctx.code << "    pop eax\n";
                    if (lexeme.lexema == LEX_MINUS)
                    {
                        ctx.code << "    neg eax\n";
                        normalize(ctx, IT::INT);
                    }
                    else
                        ctx.code << "    xor eax, 1\n";
                    ctx.code << "    push eax\n";
                    break;
                }
            }
        }

        void writeStoreEax(Context& ctx, int index)
        {
            const auto address = slot(ctx.offsets[index]);
            if (identifier(ctx, index).iddatatype == IT::INT)
                ctx.code << "    mov WORD PTR " << address << ", ax\n";
            else
                ctx.code << "    mov BYTE PTR " << address << ", al\n";
        }

        void writeStore(Context& ctx, int index)
        {
            const auto type = identifier(ctx, index).iddatatype;
            if (type == IT::STR)
            {
                copyString(ctx, ctx.offsets[index]);
                return;
            }
            ctx.code << "    pop eax\n";
            writeStoreEax(ctx, index);
        }

        void writeDeclaration(Context& ctx, const MFST::Node& node, int index)
        {
            if (findChild(ctx, node, LEX_EQUALS))
            {
                writeValue(ctx, value(ctx, node));
                writeStore(ctx, index);
            }
            else
            {
                ctx.code << "    xor eax, eax\n";
                writeStoreEax(ctx, index);
            }
        }

        void writeOutput(Context& ctx, const PolishNotation::Expression& expression)
        {
            writeValue(ctx, expression);
            switch (expression.source.resultType)
            {
            case IT::INT: ctx.code << "    call PavOutInt\n"; break;
            case IT::STR: ctx.code << "    call PavOutStr\n"; break;
            case IT::CHAR: ctx.code << "    call PavOutChar\n"; break;
            case IT::BOOL: ctx.code << "    call PavOutBool\n"; break;
            default: throw std::logic_error("Генерация кода: недопустимый тип значения для вывода");
            }
        }

        void writeInput(Context& ctx, int index)
        {
            const auto type = identifier(ctx, index).iddatatype;
            if (type == IT::STR)
                ctx.code << "    lea eax, " << slot(ctx.offsets[index]) << "\n    push eax\n    call PavInStr\n";
            else
            {
                ctx.code << (type == IT::INT ? "    call PavInInt\n" : "    call PavInChar\n");
                writeStoreEax(ctx, index);
            }
        }

        void jumpIfFalse(Context& ctx, const PolishNotation::Expression& expression, const std::string& target)
        {
            writeValue(ctx, expression);
            ctx.code << "    pop eax\n    test eax, eax\n    jz " << target << '\n';
        }

        void writeBlock(Context& ctx, const MFST::Node& first);

        void writeLoop(Context& ctx, const MFST::Node& node)
        {
            const auto start = label(ctx);
            const auto end = label(ctx);
            writeLabel(ctx, start);
            jumpIfFalse(ctx, value(ctx, node), end);
            writeBlock(ctx, child(ctx, node, -'N'));
            ctx.code << "    jmp " << start << '\n';
            writeLabel(ctx, end);
        }

        void writeChoose(Context& ctx, const MFST::Node& node)
        {
            const auto end = label(ctx);
            auto* branch = &child(ctx, node, -'Q');
            while (firstToken(ctx, *branch).lexema != LEX_RIGHTBRACKET)
            {
                if (firstToken(ctx, *branch).lexema == LEX_ELSE)
                {
                    writeBlock(ctx, child(ctx, *branch, -'N'));
                    break;
                }
                const auto next = label(ctx);
                jumpIfFalse(ctx, value(ctx, ctx.tree[branch->children.front()].lexemeIndex), next);
                writeBlock(ctx, child(ctx, *branch, -'N'));
                ctx.code << "    jmp " << end << '\n';
                writeLabel(ctx, next);
                branch = &child(ctx, *branch, -'C');
            }
            writeLabel(ctx, end);
        }

        void writeSwitch(Context& ctx, const MFST::Node& node)
        {
            writeValue(ctx, value(ctx, node));
            ctx.code << "    pop eax\n";
            const auto end = label(ctx);
            auto* branch = &child(ctx, node, -'I');
            while (ctx.tree[branch->children.front()].symbol == GRB::IntegerLiteral)
            {
                const auto match = label(ctx);
                const auto next = label(ctx);
                const MFST::Node* tail;
                for (;;)
                {
                    ctx.code << "    cmp eax, " << identifier(ctx, firstToken(ctx, *branch).idxTi).value.vint
                         << "\n    je " << match << '\n';
                    tail = &child(ctx, *branch, -'L');
                    branch = findChild(ctx, *tail, -'I');
                    if (!branch)
                        break;
                }
                ctx.code << "    jmp " << next << '\n';
                writeLabel(ctx, match);
                writeBlock(ctx, child(ctx, *tail, -'N'));
                ctx.code << "    jmp " << end << '\n';
                writeLabel(ctx, next);
                branch = &child(ctx, *tail, -'D');
            }
            if (firstToken(ctx, *branch).lexema == LEX_ELSE)
                writeBlock(ctx, child(ctx, *branch, -'N'));
            writeLabel(ctx, end);
        }

        void writeStatement(Context& ctx, const MFST::Node& node)
        {
            const int position = ctx.tree[node.children.front()].lexemeIndex;
            const auto& token = ctx.lexemes.table[position];
            switch (token.lexema)
            {
            case LEX_DECLARE: writeDeclaration(ctx, node, ctx.lexemes.table[position + 1].idxTi); break;
            case LEX_ID:
                if (findChild(ctx, node, LEX_EQUALS))
                {
                    writeValue(ctx, value(ctx, node));
                    writeStore(ctx, token.idxTi);
                }
                else
                    writeValue(ctx, value(ctx, position));
                break;
            case LEX_OUT: writeOutput(ctx, value(ctx, node)); break;
            case LEX_INP: writeInput(ctx, ctx.lexemes.table[position + 1].idxTi); break;
            case LEX_RETURN:
                if (findChild(ctx, node, -'E'))
                {
                    writeValue(ctx, value(ctx, node));
                    ctx.code << "    pop eax\n";
                }
                ctx.code << "    jmp " << ctx.returnLabel << '\n';
                break;
            case LEX_LOOP: writeLoop(ctx, node); break;
            case LEX_CHOOSE: writeChoose(ctx, node); break;
            case LEX_SWITCH: writeSwitch(ctx, node); break;
            default: throw std::logic_error("Генерация кода: инструкция не поддерживается");
            }
        }

        void writeBlock(Context& ctx, const MFST::Node& first)
        {
            for (const auto* statement = &first; firstToken(ctx, *statement).lexema != LEX_RIGHTBRACKET;)
            {
                writeStatement(ctx, *statement);
  
                statement = &ctx.tree[statement->children.back()];
            }
        }

        void writeFunction(Context& ctx, int index, const MFST::Node& body)
        {
            const auto& function = identifier(ctx, index);
            const auto name = functionName(ctx, index);
            int frameSize = 0;
            int argument = FirstArgument;
            std::vector<std::pair<int, int>> stringParameters;
            for (int i = 0; i < ctx.identifiers.size; ++i)
            {
                const auto& entry = ctx.identifiers.table[i];
                if (entry.scopeFunction != index)
                    continue;
                if (entry.idtype == IT::V || entry.iddatatype == IT::STR)
                {
                    frameSize += storageSize(entry.iddatatype);
                    ctx.offsets[i] = -frameSize;
                }
                if (entry.idtype == IT::P)
                {
                    if (entry.iddatatype == IT::STR)
                        stringParameters.emplace_back(ctx.offsets[i], argument);
                    else
                        ctx.offsets[i] = argument;
                    argument += WordSize;
                }
            }
            frameSize = (frameSize + WordSize - 1) / WordSize * WordSize;
            ctx.returnLabel = label(ctx);

            ctx.code << '\n' << name << " PROC";
            for (std::size_t i = 0; i < function.params.size(); ++i)
                ctx.code << (i == 0 ? " " : ", ") << "p" << i << ":DWORD";
            ctx.code << "\n    push ebp\n    mov ebp, esp\n";
           
            while (frameSize >= StackPage)
            {
                ctx.code << "    sub esp, " << StackPage << "\n    test BYTE PTR [esp], 0\n";
                frameSize -= StackPage;
            }
            if (frameSize != 0)
                ctx.code << "    sub esp, " << frameSize << "\n    test BYTE PTR [esp], 0\n";
            for (const auto& [destination, source] : stringParameters)
            {
                ctx.code << "    push DWORD PTR " << slot(source) << '\n';
                copyString(ctx, destination);
            }

            writeBlock(ctx, body);
            writeLabel(ctx, ctx.returnLabel);
            ctx.code << "    mov esp, ebp\n    pop ebp\n    ret";
            if (!function.params.empty())
                ctx.code << ' ' << function.params.size() * WordSize;
            ctx.code << '\n' << name << " ENDP\n";
        }
    }

    std::string Build(const LT::LexTable& lexemes, const IT::IdTable& identifiers,
                      const std::vector<MFST::Node>& tree,
                      const std::vector<PolishNotation::Expression>& expressions)
    {
        Context ctx{
            lexemes, identifiers, tree,
            std::vector<const PolishNotation::Expression*>(lexemes.size),
            std::vector<int>(identifiers.size)
        };
        for (const auto& expression : expressions)
            ctx.values.at(expression.source.first) = &expression;

        writeHeader(ctx);
        writeConstants(ctx);
        ctx.code << ".code\n";
        for (const auto* program = &ctx.tree.front(); program->children.size() > 1;
             program = &child(ctx, *program, -'S'))
        {
            const auto& header = child(ctx, *program, -'J');
            const int index = firstToken(ctx, header).idxTi;
            writeFunction(ctx, index, child(ctx, *program, -'B'));
        }
        ctx.code << "END\n";
        return ctx.code.str();
    }
}
