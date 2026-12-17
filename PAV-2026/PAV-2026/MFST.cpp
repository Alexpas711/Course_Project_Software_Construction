#include "stdafx.h"
#include "MFST.h"

#include <algorithm>
#include <iomanip>
#include <stdexcept>
#include <utility>

namespace MFST
{
    namespace
    {
        bool loopConditionIsParenthesized(const std::vector<GRBALPHABET>& tape, int position)
        {
            if (position < 4 || tape[position - 1] != LEX_RIGHTHESIS)
                return false;

            int depth = 1;
            for (int i = position - 2; i >= 2; --i)
            {
                if (tape[i] == LEX_RIGHTHESIS)
                    ++depth;
                else if (tape[i] == LEX_LEFTHESIS && --depth == 0)
                    return tape[i - 1] == LEX_LEFTHESIS && tape[i - 2] == LEX_LOOP;
            }
            return false;
        }
    }

    Mfst::Mfst(LEX::LEX plex, const GRB::Greibach& pgreibach)
        : greibach(pgreibach), lex(plex)
    {
        lenta.reserve(lex.lextable.size);
        for (int k = 0; k < lex.lextable.size; ++k)
        {
            const auto& token = lex.lextable.table[k];
            const bool integer = token.lexema == LEX_LITERAL &&
                token.idxTi >= 0 && token.idxTi < lex.idtable.size &&
                lex.idtable.table[token.idxTi].iddatatype == IT::INT;
            lenta.push_back(integer ? GRB::IntegerLiteral : GRB::Rule::Chain::T(token.lexema));
        }
        if (lenta.empty() || std::find(lenta.begin(), lenta.end(), LEX_END) != lenta.end() - 1)
            throw std::logic_error("Синтаксический анализ: маркер конца ввода должен находиться только в конце таблицы лексем");
    }

    Mfst::Mfst(const LT::LexTable& lexemes, const IT::IdTable& identifiers)
        : Mfst(LEX::LEX{lexemes, identifiers}, GRB::getGreibach())
    {
    }

    std::string Mfst::getCSt() const
    {
        std::string text;
        const auto shown = std::min<std::size_t>(st.size(), 25);
        for (auto it = st.c.rbegin(); it != st.c.rbegin() + shown; ++it)
            text += GRB::Rule::Chain::alphabet_to_char(*it);
        if (shown < st.size())
            text += "...";
        return text;
    }

    std::string Mfst::getCLenta() const
    {
        std::string text;
        const auto size = static_cast<int>(lenta.size());
        const int end = std::min(size, lenta_position + 25);
        for (int k = lenta_position; k < end; ++k)
            text += GRB::Rule::Chain::alphabet_to_char(lenta[k]);
        if (end < size)
            text += "...";
        return text;
    }

    void Mfst::traceStep(const std::string& description)
    {
        *trace << std::left << std::setw(5) << traceNumber++ << ": "
               << std::setw(28) << description
               << std::setw(30) << getCLenta() << getCSt() << std::endl;
    }

    void Mfst::savestate()
    {
        storestate.push({lenta_position, nrule, nrulechain, st, sto, applied.size(), mainSeen});
        if (trace)
            traceStep("SAVESTATE: " + std::to_string(storestate.size()));
    }

    bool Mfst::reststate()
    {
        if (storestate.empty())
            return false;

        auto& state = storestate.top();
        lenta_position = state.lenta_position;
        st = std::move(state.st);
        sto = std::move(state.sto);
        nrule = state.nrule;
        nrulechain = state.nrulechain;
        applied.resize(state.appliedSize);
        mainSeen = state.mainSeen;
        storestate.pop();
        if (trace)
            traceStep("RESSTATE");
        return true;
    }

    void Mfst::push_chain(const GRB::Rule& rule, const GRB::Rule::Chain& chain)
    {
        for (int k = chain.size - 1; k >= 0; --k)
        {
            st.push(chain.nt[k]);
            sto.push(rule.getTerminalError(chain, k));
        }
    }

    Mfst::RC_STEP Mfst::step()
    {
        if (lenta_position == static_cast<int>(lenta.size()))
        {
            if (trace)
                traceStep("LENTA_END");
            return LENTA_END;
        }
        if (st.empty() || st.top() == greibach.stbottomT)
            return SURPRISE;

        const auto symbol = st.top();
        const auto terminal = lenta[lenta_position];
        if (GRB::Rule::Chain::isN(symbol))
        {
            GRB::Rule rule;
            nrule = greibach.getRule(symbol, rule);
            if (nrule < 0)
                return NS_ERROR;

            GRB::Rule::Chain chain;
            nrulechain = rule.getNextChain(terminal, chain, nrulechain + 1);
            if (nrulechain >= 0)
            {
                if (trace)
                {
                    char ruleText[205];
                    traceStep(rule.getCRule(ruleText, nrulechain));
                }
                GRB::Rule::Chain alternative;
                if (rule.getNextChain(terminal, alternative, nrulechain + 1) >= 0)
                    savestate();

                applied.push_back({lenta_position, nrule, nrulechain});
                st.pop();
                sto.pop();
                push_chain(rule, chain);
                if (trace)
                    traceStep("");
                if (chain.size == 0)
                    nrulechain = -1;
                return NS_OK;
            }

            savediagnosis(symbol, rule.iderror);
            if (trace)
                traceStep(std::string("FAIL ") + GRB::Rule::Chain::alphabet_to_char(symbol));
            return reststate() ? NS_NORULECHAIN : NS_NORULE;
        }

        if (symbol == terminal)
        {
            if ((terminal == LEX_MAIN && mainSeen) || (terminal == LEX_END && !mainSeen))
            {
                savediagnosis(symbol, terminal == LEX_MAIN ? 202 : 201);
                if (trace)
                    traceStep("FAIL main");
                return NS_NORULE;
            }
            if (terminal == LEX_MAIN)
                mainSeen = true;
            ++lenta_position;
            st.pop();
            sto.pop();
            nrulechain = -1;
            if (trace)
                traceStep("");
            return TS_OK;
        }

        savediagnosis(symbol, sto.top());
        if (trace)
            traceStep(std::string("FAIL ") + GRB::Rule::Chain::alphabet_to_char(symbol));
        return reststate() ? TS_NOK : NS_NORULE;
    }

    bool Mfst::start(std::ostream* output)
    {
        lenta_position = 0;
        nrule = nrulechain = -1;
        st = {};
        sto = {};
        storestate = {};
        st.push(greibach.stbottomT);
        st.push(greibach.startN);
        sto.push(GRB_ERROR_SERIES);
        sto.push(GRB_ERROR_SERIES);
        applied.clear();
        nodes.clear();
        error.reset();
        diagnosticPosition = -1;
        mainSeen = false;
        trace = output;
        traceNumber = 0;

        if (trace)
            *trace << "\nШаг  : Правило                     Входная лента                 Стек" << std::endl;

        RC_STEP rc_step = step();
        while (rc_step == NS_OK || rc_step == NS_NORULECHAIN || rc_step == TS_OK || rc_step == TS_NOK)
            rc_step = step();

        const bool matched = rc_step == LENTA_END && st.size() == 1 && st.top() == greibach.stbottomT;
        if (matched)
        {
            error = checkReturns();
            if (!error)
            {
                buildTree();
                if (trace)
                    traceStep("----->LENTA_END");
            }
        }
        else if (!error)
        {
            savediagnosis(0, 200);
        }

        trace = nullptr;
        return matched && !error;
    }

    void Mfst::savediagnosis(GRBALPHABET symbol, int code)
    {
        const auto position = std::min(lenta_position, static_cast<int>(lenta.size()) - 1);
        if (position <= diagnosticPosition)
            return;

        const auto terminal = lenta[position];
        if ((symbol == -'N' || symbol == -'B') &&
            (terminal == LEX_END || terminal == LEX_FUNCTION))
            code = 229;
        else if (symbol == -'N' && terminal == LEX_DECLARE)
            code = 230;
        else if (code == 218 && symbol == LEX_RIGHTHESIS &&
                 loopConditionIsParenthesized(lenta, position))
            code = 228;

        const auto& token = lex.lextable.table[position];
        error = Error::geterrorin(code, token.sn, token.col);
        diagnosticPosition = position;
    }

    std::optional<Error::ERROR> Mfst::checkReturns() const
    {
        int depth = 0;
        int lastReturnEnd = -1;
        bool requiresValue = false;
        const auto size = static_cast<int>(lenta.size());
        for (int i = 0; i < size; ++i)
        {
            const auto& token = lex.lextable.table[i];
            switch (lenta[i])
            {
            case LEX_FUNCTION:
            {
                const auto type = i + 2 < size ? lenta[i + 2] : 0;
                requiresValue = type == LEX_TYPE_INT || type == LEX_TYPE_STR ||
                                type == LEX_TYPE_BOOL || type == LEX_TYPE_CHAR;
                lastReturnEnd = -1;
                break;
            }
            case LEX_LEFTBRACKET:
                ++depth;
                break;
            case LEX_RIGHTBRACKET:
                if (--depth == 0 && requiresValue && lastReturnEnd != i - 1)
                    return Error::geterrorin(231, token.sn, token.col);
                break;
            case LEX_RETURN:
            {
                const bool hasValue = lenta[i + 1] != LEX_SEMICOLON;
                if (requiresValue && !hasValue)
                    return Error::geterrorin(232, token.sn, token.col);
                if (!requiresValue && hasValue)
                    return Error::geterrorin(233, token.sn, token.col);

                if (requiresValue && depth == 1)
                {

                    const auto end = std::find(lenta.begin() + i + 1, lenta.end(), LEX_SEMICOLON);
                    i = static_cast<int>(end - lenta.begin());
                    lastReturnEnd = i;
                }
                break;
            }
            }
        }
        return std::nullopt;
    }

    void Mfst::buildTree()
    {
        std::vector<std::pair<GRBALPHABET, std::size_t>> pending{{greibach.startN, 0}};
        int position = 0;
        std::size_t nextRule = 0;
        while (!pending.empty())
        {
            const auto [symbol, parent] = pending.back();
            pending.pop_back();
            const auto node = nodes.size();
            if (node != 0)
                nodes[parent].children.push_back(node);

            if (GRB::Rule::Chain::isT(symbol))
            {
                nodes.push_back({symbol, position++, {}});
                continue;
            }

            nodes.push_back({symbol, -1, {}});
            const auto& result = applied[nextRule++];
            const auto& chain = greibach.getRule(result.nrule).chains[result.nrulechain];
            for (int k = chain.size - 1; k >= 0; --k)
                pending.emplace_back(chain.nt[k], node);
        }
    }

    const std::optional<Error::ERROR>& Mfst::diagnosis() const
    {
        return error;
    }

    const std::vector<Node>& Mfst::tree() const
    {
        return nodes;
    }

    void Mfst::printrules(std::ostream& output) const
    {
        output << "\n=== ПРИМЕНЁННЫЕ ПРАВИЛА ===\n";
        for (std::size_t k = 0; k < applied.size(); ++k)
        {
            const auto& state = applied[k];
            char ruleText[205];
            output << std::left << std::setw(5) << state.lenta_position << ": "
                   << greibach.rules[state.nrule].getCRule(ruleText, state.nrulechain) << '\n';
        }
    }

    void Mfst::printTree(std::ostream& output) const
    {
        output << "\n=== PARSE TREE ===\n";
        for (std::size_t k = 0; k < nodes.size(); ++k)
        {
            const auto& node = nodes[k];
            output << k << ' ' << GRB::Rule::Chain::alphabet_to_char(node.symbol);
            if (node.lexemeIndex >= 0)
            {
                const auto& token = lex.lextable.table[node.lexemeIndex];
                output << " LT[" << node.lexemeIndex << "] (" << token.sn << ':' << token.col << ")\n";
                continue;
            }
            output << " ->";
            for (const auto child : node.children)
                output << ' ' << child;
            output << '\n';
        }
    }
}
