#pragma once

#include <vector>
#include "IT.h"
#include "LT.h"

namespace PolishNotation
{
    struct SourceExpression
    {
        int first;
        int end;
        IT::IDDATATYPE resultType;
    };

    enum class Kind { Operand, Unary, Binary, Call };

    struct Token
    {
        Kind kind;
        int lexemeIndex;
        int argumentCount = 0;
    };

    struct Expression
    {
        SourceExpression source;
        std::vector<Token> tokens;
    };

    std::vector<Expression> Build(const LT::LexTable& lexemes,
                                  const std::vector<SourceExpression>& sources);
}
