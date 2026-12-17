#include "PolishNotation.h"

#include <stdexcept>

namespace PolishNotation
{
    namespace
    {
        struct Group
        {
            std::size_t firstOperation;
            int callee = -1;
            int completedArguments = 0;
        };

        int binaryPriority(char symbol)
        {
            switch (symbol)
            {
            case LEX_OR: return 1;
            case LEX_AND: return 2;
            case LEX_EQ: case LEX_NE: case LEX_LESS: case LEX_GREATER:
            case LEX_LE: case LEX_GE: return 3;
            case LEX_PLUS: case LEX_MINUS: return 4;
            case LEX_STAR: case LEX_DIRSLASH: return 5;
            default: throw std::logic_error("ПОЛИЗ: ожидалась бинарная операция");
            }
        }

        int priority(const LT::LexTable& lexemes, const Token& operation)
        {
            if (operation.kind == Kind::Unary)
                return 6;
            return binaryPriority(lexemes.table[operation.lexemeIndex].lexema);
        }

        void emitOperations(std::vector<Token>& operations, std::size_t first,
                            std::vector<Token>& output)
        {
            while (operations.size() > first)
            {
                output.push_back(operations.back());
                operations.pop_back();
            }
        }

        Expression buildExpression(const LT::LexTable& lexemes, const SourceExpression& source)
        {
            if (source.first < 0 || source.first >= source.end || source.end > lexemes.size)
                throw std::logic_error("ПОЛИЗ: неверные границы выражения");

            Expression expression{source, {}};
            auto& output = expression.tokens;
            std::vector<Token> operations;
            std::vector<Group> groups;
            bool expectsOperand = true;

            for (int position = source.first; position < source.end; ++position)
            {
                const char symbol = lexemes.table[position].lexema;
                switch (symbol)
                {
                case LEX_ID:
                case LEX_LITERAL:
                    if (symbol == LEX_ID && position + 1 < source.end &&
                        lexemes.table[position + 1].lexema == LEX_LEFTHESIS)
                    {
                        groups.push_back({operations.size(), position});
                        ++position;
                        expectsOperand = true;
                    }
                    else
                    {
                        output.push_back({Kind::Operand, position});
                        expectsOperand = false;
                    }
                    break;
                case LEX_LEFTHESIS:
                    groups.push_back({operations.size()});
                    expectsOperand = true;
                    break;
                case LEX_COMMA:
                    if (groups.empty() || groups.back().callee < 0 || expectsOperand)
                        throw std::logic_error("ПОЛИЗ: неожиданный разделитель аргументов");
                    emitOperations(operations, groups.back().firstOperation, output);
                    ++groups.back().completedArguments;
                    expectsOperand = true;
                    break;
                case LEX_RIGHTHESIS:
                {
                    if (groups.empty())
                        throw std::logic_error("ПОЛИЗ: неожиданная закрывающая скобка");
                    const auto group = groups.back();
                    groups.pop_back();
                    if (expectsOperand && (group.callee < 0 || group.completedArguments != 0))
                        throw std::logic_error("ПОЛИЗ: перед закрывающей скобкой ожидался операнд");
                    emitOperations(operations, group.firstOperation, output);
                    if (group.callee >= 0)
                    {
                        const int count = expectsOperand ? 0 : group.completedArguments + 1;
                        output.push_back({Kind::Call, group.callee, count});
                    }
                    expectsOperand = false;
                    break;
                }
                default:
                    if (expectsOperand)
                    {
                        if (symbol != LEX_MINUS && symbol != LEX_NOT)
                            throw std::logic_error("ПОЛИЗ: ожидалась унарная операция");

                        operations.push_back({Kind::Unary, position});
                        break;
                    }
                    const std::size_t first = groups.empty() ? 0 : groups.back().firstOperation;
                    const int currentPriority = binaryPriority(symbol);

                    while (operations.size() > first &&
                           priority(lexemes, operations.back()) >= currentPriority)
                    {
                        output.push_back(operations.back());
                        operations.pop_back();
                    }
                    operations.push_back({Kind::Binary, position});
                    expectsOperand = true;
                    break;
                }
            }

            if (!groups.empty() || expectsOperand)
                throw std::logic_error("ПОЛИЗ: выражение не завершено");
            emitOperations(operations, 0, output);
            return expression;
        }
    }

    std::vector<Expression> Build(const LT::LexTable& lexemes,
                                  const std::vector<SourceExpression>& sources)
    {
        std::vector<Expression> expressions;
        expressions.reserve(sources.size());
        for (const auto& source : sources)
            expressions.push_back(buildExpression(lexemes, source));
        return expressions;
    }
}
