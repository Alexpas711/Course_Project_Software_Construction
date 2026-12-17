#pragma once

#include "MFST.h"
#include "PolishNotation.h"

namespace CodeGeneration
{
    std::string Build(const LT::LexTable& lexemes, const IT::IdTable& identifiers,
                      const std::vector<MFST::Node>& tree,
                      const std::vector<PolishNotation::Expression>& expressions);
}
