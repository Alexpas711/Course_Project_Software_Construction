#include "stdafx.h"
#include "Semantic.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <unordered_set>

namespace Semantic
{
    namespace
    {
        struct TokenRange
        {
            int first = -1;
            int end = -1;
        };
        struct ParenthesizedValue
        {
            int next = -1;
            IT::IDDATATYPE type = IT::UNDEF;
        };

        class Analyzer
        {
        public:
            Analyzer(LT::LexTable& lexemes, const IT::IdTable& identifiers,
                     const std::vector<MFST::Node>& tree, std::vector<Error::ERROR>& errors,
                     std::vector<PolishNotation::SourceExpression>* expressions = nullptr)
                : lexemes(lexemes), identifiers(identifiers), tree(tree), errors(errors),
                  expressions(expressions), ranges(tree.size()), groups(lexemes.size)
            {
                for (std::size_t i = tree.size(); i > 0; --i)
                {
                    const auto& node = tree[i - 1];
                    auto& range = ranges[i - 1];
                    if (node.lexemeIndex >= 0)
                    {
                        range = {node.lexemeIndex, node.lexemeIndex + 1};
                        continue;
                    }
                    for (auto child : node.children)
                    {
                        const auto& part = ranges[child];
                        if (part.first < 0)
                            continue;
                        if (range.first < 0)
                            range.first = part.first;
                        range.end = part.end;
                    }
                }
            }

            bool run()
            {
                const auto firstError = errors.size();
                collectDeclarations();
                for (const auto& node : tree)
                {
                    switch (node.symbol)
                    {
                    case -'B': case -'N': checkStatement(node); break;
                    case -'Q': case -'C': checkBranch(node); break;
                    }
                }
                std::stable_sort(errors.begin() + firstError, errors.end(),
                    [](const Error::ERROR& a, const Error::ERROR& b)
                    {
                        if (a.inext.line != b.inext.line)
                            return a.inext.line < b.inext.line;
                        return a.inext.col < b.inext.col;
                    });
                if (errors.size() != firstError)
                    return false;

                for (const auto& [position, index] : bindings)
                    lexemes.table[position].idxTi = index;
                return true;
            }

        private:
            LT::LexTable& lexemes;
            const IT::IdTable& identifiers;
            const std::vector<MFST::Node>& tree;
            std::vector<Error::ERROR>& errors;
            std::vector<PolishNotation::SourceExpression>* expressions;
            std::vector<TokenRange> ranges;
            std::map<std::string, int> subprograms;
            std::map<std::pair<int, std::string>, int> localNames;
            std::vector<ParenthesizedValue> groups;
            std::vector<std::pair<int, int>> bindings;
            int initializing = TI_NULLIDX;

            void diagnose(int code, int position)
            {
                const auto& token = lexemes.table[position];
                errors.push_back(Error::geterrorin(code, token.sn, token.col));
            }

            std::size_t childWithSymbol(const MFST::Node& node, GRBALPHABET symbol) const
            {
                for (auto child : node.children)
                    if (tree[child].symbol == symbol)
                        return child;
                throw std::logic_error("Семантический анализ: отсутствует необходимый узел дерева разбора");
            }

            void collectDeclarations()
            {
                for (int index = 0; index < identifiers.size; ++index)
                {
                    const auto& entry = identifiers.table[index];
                    if (entry.idtype != IT::F)
                        continue;

                    const auto [existing, inserted] = subprograms.emplace(entry.id, index);
                    if (!inserted)
                        diagnose(identifiers.table[existing->second].isLib ? 302 : 301, entry.idxfirstLE);
                    if (entry.params.size() > 8)
                        diagnose(318, entry.idxfirstLE);
                }

                for (int index = 0; index < identifiers.size; ++index)
                {
                    const auto& entry = identifiers.table[index];
                    if (entry.idtype != IT::V && entry.idtype != IT::P)
                        continue;

                    const auto global = subprograms.find(entry.id);
                    if (global != subprograms.end())
                        diagnose(identifiers.table[global->second].isLib ? 302 : 301, entry.idxfirstLE);

                    if (!localNames.emplace(std::make_pair(entry.scopeFunction, entry.id), index).second)
                        diagnose(301, entry.idxfirstLE);
                }
            }

            int resolveName(int position) const
            {
                const auto& token = lexemes.table[position];
                const auto match = localNames.find({token.scope, token.text});
                if (match != localNames.end())
                {
                    const auto& entry = identifiers.table[match->second];
                    if (entry.idtype == IT::P ||
                        (entry.idxfirstLE < position && match->second != initializing))
                        return match->second;
                }
                const auto global = subprograms.find(token.text);
                return global == subprograms.end() ? TI_NULLIDX : global->second;
            }

            IT::IDDATATYPE variableType(int position)
            {
                const int index = resolveName(position);
                if (index == TI_NULLIDX)
                    diagnose(300, position);
                else
                {
                    const auto& entry = identifiers.table[index];
                    if (entry.idtype == IT::V || entry.idtype == IT::P)
                    {
                        bindings.emplace_back(position, index);
                        return entry.iddatatype;
                    }
                    diagnose(303, position);
                }
                return IT::UNDEF;
            }

            const IT::Entry& literal(int position) const
            {
                const auto& token = lexemes.table[position];
                return identifiers.table[token.idxTi];
            }

            const IT::Entry* resolveCall(int position)
            {
                const int index = resolveName(position);
                if (index == TI_NULLIDX)
                    diagnose(300, position);
                else
                {
                    const auto& entry = identifiers.table[index];
                    if (entry.idtype == IT::F)
                    {
                        bindings.emplace_back(position, index);
                        return &entry;
                    }
                    diagnose(304, position);
                }
                return nullptr;
            }

            IT::IDDATATYPE literalType(int position)
            {
                const auto& entry = literal(position);
                if (entry.iddatatype == IT::STR && entry.value.vstr.find('\0') != std::string::npos)
                {
                    diagnose(319, position);
                    return IT::UNDEF;
                }
                return entry.iddatatype;
            }

            bool typesKnown(IT::IDDATATYPE first, IT::IDDATATYPE second) const
            {
                return first != IT::UNDEF && second != IT::UNDEF;
            }

            IT::IDDATATYPE binaryType(int position, IT::IDDATATYPE left, IT::IDDATATYPE right)
            {
                if (!typesKnown(left, right))
                    return IT::UNDEF;

                switch (lexemes.table[position].lexema)
                {
                case LEX_PLUS: case LEX_MINUS: case LEX_STAR: case LEX_DIRSLASH:
                    if (left == IT::INT && right == IT::INT)
                        return IT::INT;
                    break;
                case LEX_EQ: case LEX_NE:
                    if (left == right && (left == IT::INT || left == IT::BOOL || left == IT::CHAR))
                        return IT::BOOL;
                    break;
                case LEX_LESS: case LEX_GREATER: case LEX_LE: case LEX_GE:
                    if (left == right && (left == IT::INT || left == IT::CHAR))
                        return IT::BOOL;
                    break;
                case LEX_AND: case LEX_OR:
                    if (left == IT::BOOL && right == IT::BOOL)
                        return IT::BOOL;
                    break;
                }
                diagnose(305, position);
                return IT::UNDEF;
            }

            char current(const TokenRange& remaining) const
            {
                if (remaining.first == remaining.end)
                    return LEX_END;
                return lexemes.table[remaining.first].lexema;
            }

            IT::IDDATATYPE parseOr(TokenRange& remaining)
            {
                auto left = parseAnd(remaining);
                while (current(remaining) == LEX_OR)
                {
                    const int op = remaining.first++;
                    left = binaryType(op, left, parseAnd(remaining));
                }
                return left;
            }

            IT::IDDATATYPE parseAnd(TokenRange& remaining)
            {
                auto left = parseComparison(remaining);
                while (current(remaining) == LEX_AND)
                {
                    const int op = remaining.first++;
                    left = binaryType(op, left, parseComparison(remaining));
                }
                return left;
            }

            bool isComparison(char symbol) const
            {
                switch (symbol)
                {
                case LEX_EQ: case LEX_NE: case LEX_LESS: case LEX_GREATER:
                case LEX_LE: case LEX_GE:
                    return true;
                default:
                    return false;
                }
            }

            IT::IDDATATYPE parseComparison(TokenRange& remaining)
            {
                auto left = parseSum(remaining);
                while (isComparison(current(remaining)))
                {
                    const int op = remaining.first++;
                    left = binaryType(op, left, parseSum(remaining));
                }
                return left;
            }

            IT::IDDATATYPE parseSum(TokenRange& remaining)
            {
                auto left = parseTerm(remaining);
                while (current(remaining) == LEX_PLUS || current(remaining) == LEX_MINUS)
                {
                    const int op = remaining.first++;
                    left = binaryType(op, left, parseTerm(remaining));
                }
                return left;
            }

            IT::IDDATATYPE parseTerm(TokenRange& remaining)
            {
                auto left = parseUnary(remaining);
                while (current(remaining) == LEX_STAR || current(remaining) == LEX_DIRSLASH)
                {
                    const char symbol = current(remaining);
                    const int op = remaining.first++;
                    if (symbol == LEX_DIRSLASH && current(remaining) == LEX_LITERAL)
                    {
                        const auto& divisor = literal(remaining.first);
                        if (divisor.iddatatype == IT::INT && divisor.value.vint == 0)
                            diagnose(320, op);
                    }
                    left = binaryType(op, left, parseUnary(remaining));
                }
                return left;
            }

            IT::IDDATATYPE parseUnary(TokenRange& remaining)
            {
                const int first = remaining.first;
                while (current(remaining) == LEX_NOT || current(remaining) == LEX_MINUS)
                    ++remaining.first;
                const int last = remaining.first;
                auto type = parsePrimary(remaining);

                for (int op = last - 1; op >= first; --op)
                {
                    const auto expected = lexemes.table[op].lexema == LEX_MINUS ? IT::INT : IT::BOOL;
                    if (!requireType(type, expected, 305, op))
                        return IT::UNDEF;
                }
                return type;
            }

            IT::IDDATATYPE takeGroup(TokenRange& remaining, int opening) const
            {
                const auto& group = groups[opening];
                remaining.first = group.next;
                return group.type;
            }

            IT::IDDATATYPE parsePrimary(TokenRange& remaining)
            {
                const char symbol = current(remaining);
                const int position = remaining.first++;
                switch (symbol)
                {
                case LEX_LITERAL:
                    return literalType(position);
                case LEX_ID:
                    if (current(remaining) == LEX_LEFTHESIS)
                        return takeGroup(remaining, remaining.first);
                    return variableType(position);
                case LEX_LEFTHESIS:
                    return takeGroup(remaining, position);
                default:
                    throw std::logic_error("Семантический анализ: в выражении отсутствует операнд");
                }
            }

            IT::IDDATATYPE parseCall(TokenRange arguments, int callee, bool wantsResult)
            {
                const auto* function = resolveCall(callee);
                std::size_t argumentCount = 0;
                while (arguments.first < arguments.end)
                {
                    const int argumentStart = arguments.first;
                    const auto type = parseOr(arguments);
                    if (function && argumentCount < function->params.size())
                        requireType(type, function->params[argumentCount], 314, argumentStart);
                    ++argumentCount;
                    if (current(arguments) != LEX_COMMA)
                        break;
                    ++arguments.first;
                }
                if (arguments.first != arguments.end)
                    throw std::logic_error("Семантический анализ: неверный список аргументов");
                if (!function)
                    return IT::UNDEF;

                if (argumentCount != function->params.size())
                    diagnose(313, callee);
                if (wantsResult && function->isProcedure)
                    diagnose(315, callee);
                if (!wantsResult && !function->isProcedure)
                    diagnose(316, callee);

                return wantsResult ? function->iddatatype : IT::UNDEF;
            }

            IT::IDDATATYPE parseValue(TokenRange range)
            {
                const auto type = parseOr(range);
                if (range.first != range.end)
                    throw std::logic_error("Семантический анализ: не удалось обработать выражение целиком");
                return type;
            }

            void prepareGroups(TokenRange range, bool statementCall)
            {
               
                std::vector<int> openings;
                for (int position = range.first; position < range.end; ++position)
                {
                    const auto symbol = lexemes.table[position].lexema;
                    if (symbol == LEX_LEFTHESIS)
                        openings.push_back(position);
                    if (symbol != LEX_RIGHTHESIS)
                        continue;
                    if (openings.empty())
                        throw std::logic_error("Семантический анализ: неожиданная закрывающая скобка");

                    const int opening = openings.back();
                    openings.pop_back();
                    const TokenRange content{opening + 1, position};
                    const int callee = opening - 1;
                    const bool isCall = opening > range.first && lexemes.table[callee].lexema == LEX_ID;
                    const bool wantsResult = !statementCall || callee != range.first;
                    const auto type = isCall ? parseCall(content, callee, wantsResult) : parseValue(content);
                    groups[opening] = {position + 1, type};
                }
                if (!openings.empty())
                    throw std::logic_error("Семантический анализ: отсутствует закрывающая скобка");
            }

            IT::IDDATATYPE expression(TokenRange range, bool statementCall = false)
            {
                prepareGroups(range, statementCall);
                const auto type = parseValue(range);
                if (expressions)
                    expressions->push_back({range.first, range.end, type});
                return type;
            }

            bool requireType(IT::IDDATATYPE actual, IT::IDDATATYPE expected,
                             int diagnostic, int position)
            {
                if (!typesKnown(actual, expected) || actual == expected)
                    return true;
                diagnose(diagnostic, position);
                return false;
            }

            TokenRange expressionRange(const MFST::Node& statement) const
            {
                return ranges[childWithSymbol(statement, -'E')];
            }

            void checkInitializer(const MFST::Node& statement, int name)
            {
                if (lexemes.table[name + 2].lexema != LEX_EQUALS)
                    return;
                initializing = lexemes.table[name].idxTi;
                const auto expected = identifiers.table[initializing].iddatatype;
                const auto range = expressionRange(statement);
                const auto actual = expression(range);
                initializing = TI_NULLIDX;
                requireType(actual, expected, 307, range.first);
                if (actual == IT::STR && expected == IT::STR &&
                    (range.end - range.first != 1 || lexemes.table[range.first].lexema != LEX_LITERAL))
                    diagnose(308, range.first);
            }

            void checkAssign(const MFST::Node& statement, int name)
            {
                const auto target = variableType(name);
                const auto range = expressionRange(statement);
                requireType(expression(range), target, 306, range.first);
            }

            void checkProcedureCall(const MFST::Node& statement, int name)
            {
                const int end = ranges[childWithSymbol(statement, LEX_SEMICOLON)].first;
                expression({name, end}, true);
            }

            void checkReturn(const MFST::Node& statement, int first)
            {
                
                if (lexemes.table[first + 1].lexema == LEX_SEMICOLON)
                    return;
                const auto range = expressionRange(statement);
                const auto& function = identifiers.table[lexemes.table[first].scope];
                requireType(expression(range), function.iddatatype, 312, range.first);
            }

            void checkOut(const MFST::Node& statement)
            {
                expression(expressionRange(statement));
            }

            void checkInp(int name)
            {
                if (variableType(name) == IT::BOOL)
                    diagnose(317, name);
            }

            void checkLoop(const MFST::Node& statement)
            {
                const auto range = expressionRange(statement);
                requireType(expression(range), IT::BOOL, 309, range.first);
            }

            void checkSwitch(const MFST::Node& statement)
            {
                const auto range = expressionRange(statement);
                requireType(expression(range), IT::INT, 310, range.first);
                checkLabels(childWithSymbol(statement, -'I'));
            }

            void checkStatement(const MFST::Node& statement)
            {
                const int first = tree[statement.children.front()].lexemeIndex;
                switch (lexemes.table[first].lexema)
                {
                case LEX_DECLARE:
                    checkInitializer(statement, first + 1);
                    break;
                case LEX_ID:
                    if (lexemes.table[first + 1].lexema == LEX_EQUALS)
                        checkAssign(statement, first);
                    else
                        checkProcedureCall(statement, first);
                    break;
                case LEX_RETURN:
                    checkReturn(statement, first);
                    break;
                case LEX_OUT:
                    checkOut(statement);
                    break;
                case LEX_INP:
                    checkInp(first + 1);
                    break;
                case LEX_LOOP:
                    checkLoop(statement);
                    break;
                case LEX_SWITCH:
                    checkSwitch(statement);
                    break;
                }
            }

            void checkBranch(const MFST::Node& branch)
            {
                const int first = tree[branch.children.front()].lexemeIndex;
                const auto symbol = lexemes.table[first].lexema;
                if (symbol == LEX_ELSE || symbol == LEX_RIGHTBRACKET)
                    return;
                const int end = ranges[childWithSymbol(branch, LEX_COLON)].first;
                requireType(expression({first, end}), IT::BOOL, 309, first);
            }

            void checkLabels(std::size_t node)
            {
                std::unordered_set<int> values;
                while (tree[tree[node].children.front()].symbol == GRB::IntegerLiteral)
                {
                    const int position = tree[tree[node].children.front()].lexemeIndex;
                    if (!values.insert(literal(position).value.vint).second)
                        diagnose(311, position);
                     
                    const auto& tail = tree[tree[node].children.back()];
                    node = tail.children.back();
                }
            }
        };
    }

    bool Run(LT::LexTable& lexemes, const IT::IdTable& identifiers,
             const std::vector<MFST::Node>& tree, std::vector<Error::ERROR>& errors)
    {
        return Analyzer(lexemes, identifiers, tree, errors).run();
    }

    bool Run(LT::LexTable& lexemes, const IT::IdTable& identifiers,
             const std::vector<MFST::Node>& tree, std::vector<Error::ERROR>& errors,
             std::vector<PolishNotation::SourceExpression>& expressions)
    {
        std::vector<PolishNotation::SourceExpression> checked;
        if (!Analyzer(lexemes, identifiers, tree, errors, &checked).run())
            return false;
        expressions = std::move(checked);
        return true;
    }
}
