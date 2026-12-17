#pragma once

#include <iosfwd>
#include <optional>
#include <stack>
#include <vector>

#include "GRB.h"
#include "Lex.h"

namespace MFST
{
    class MFSTSTSTACK : public std::stack<GRBALPHABET>
    {
    public:
        using std::stack<GRBALPHABET>::c;
    };

    struct MfstState
    {
        int lenta_position;
        short nrule;
        short nrulechain;
        MFSTSTSTACK st;
        MFSTSTSTACK sto;
        std::size_t appliedSize;
        bool mainSeen;
    };

    struct Node
    {
        GRBALPHABET symbol;
        int lexemeIndex; 
        std::vector<std::size_t> children;
    };

    class Mfst
    {
    public:
        Mfst(LEX::LEX plex, const GRB::Greibach& pgreibach);
        Mfst(const LT::LexTable& lexemes, const IT::IdTable& identifiers);

        bool start(std::ostream* output = nullptr);
        const std::optional<Error::ERROR>& diagnosis() const;
        const std::vector<Node>& tree() const;
        void printTree(std::ostream& output) const;
        void printrules(std::ostream& output) const;

    private:
        enum RC_STEP
        {
            NS_OK, NS_NORULE, NS_NORULECHAIN, NS_ERROR, TS_OK, TS_NOK, LENTA_END, SURPRISE
        };

        struct AppliedRule
        {
            int lenta_position;
            short nrule;
            short nrulechain;
        };

        void savestate();
        bool reststate();
        void push_chain(const GRB::Rule& rule, const GRB::Rule::Chain& chain);
        RC_STEP step();
        void savediagnosis(GRBALPHABET symbol, int code);
        std::optional<Error::ERROR> checkReturns() const;
        void buildTree();

        std::string getCSt() const;
        std::string getCLenta() const;
        void traceStep(const std::string& description);

        std::vector<GRBALPHABET> lenta;
        int lenta_position = 0;
        short nrule = -1;
        short nrulechain = -1;
        GRB::Greibach greibach;
        LEX::LEX lex;
        MFSTSTSTACK st;
        MFSTSTSTACK sto; 
        std::stack<MfstState> storestate;
        std::vector<AppliedRule> applied;
        std::vector<Node> nodes;
        std::optional<Error::ERROR> error;
        int diagnosticPosition = -1;
        bool mainSeen = false;
        std::ostream* trace = nullptr;
        int traceNumber = 0;
    };
}
