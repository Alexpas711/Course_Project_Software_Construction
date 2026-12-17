#pragma once

#include "MFST.h"
#include "PolishNotation.h"

namespace Semantic
{
    bool Run(LT::LexTable& lexemes, const IT::IdTable& identifiers,
             const std::vector<MFST::Node>& tree, std::vector<Error::ERROR>& errors);
    bool Run(LT::LexTable& lexemes, const IT::IdTable& identifiers,
             const std::vector<MFST::Node>& tree, std::vector<Error::ERROR>& errors,
             std::vector<PolishNotation::SourceExpression>& expressions);
}
