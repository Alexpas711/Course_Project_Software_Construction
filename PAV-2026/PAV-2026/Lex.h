#pragma once
#include <vector>
#include "LT.h"
#include "IT.h"
#include "In.h"
#include "Error.h"

namespace LEX
{
    struct LEX
    {
        LT::LexTable lextable;
        IT::IdTable idtable;
    };
}

namespace Lexer
{

    bool Run(LT::LexTable& lextable, IT::IdTable& idtable, const In::IN& in,
             std::vector<Error::ERROR>& errors);
}
