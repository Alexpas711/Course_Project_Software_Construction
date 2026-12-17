#include "FST.h"
#include <algorithm>
#include <cstdarg>
#include <memory>

namespace FST
{
    RELATION::RELATION(char c, short ns) : symbol(c), nnode(ns)
    {
    }

    NODE::NODE(short n, RELATION rel, ...) : n_relation(n), relations(new RELATION[n])
    {
        relations[0] = rel;
        va_list args;
        va_start(args, rel);
        for (short i = 1; i < n; ++i)
            relations[i] = va_arg(args, RELATION);
        va_end(args);
    }

    FST::FST(const char* s, short ns, NODE n, ...)
        : string(s), nstates(ns), nodes(nullptr), ownedNodes(new NODE[ns])
    {
        ownedNodes[0] = n;
        va_list args;
        va_start(args, n);
        for (short i = 1; i < ns; ++i)
            ownedNodes[i] = va_arg(args, NODE);
        va_end(args);
        nodes = ownedNodes;
    }

    FST::FST(const char* s, const FST& graph)
        : string(s), nstates(graph.nstates), nodes(graph.nodes)
    {
    }

    FST::~FST()
    {
        if (!ownedNodes)
            return;

        for (short i = 0; i < nstates; ++i)
            delete[] ownedNodes[i].relations;
        delete[] ownedNodes;
    }

    static bool step(const FST& fst, int position, const int* rstates, int* next)
    {
        bool matched = false;
        for (short i = 0; i < fst.nstates; ++i)
        {
            if (rstates[i] != position)
                continue;

            const auto& node = fst.nodes[i];
            for (short j = 0; j < node.n_relation; ++j)
            {
                const auto& relation = node.relations[j];
                if (relation.symbol == fst.string[position])
                {
                    next[relation.nnode] = position + 1;
                    matched = true;
                }
            }
        }
        return matched;
    }

    bool execute(FST& fst)
    {
        auto rstates = std::make_unique<int[]>(fst.nstates);
        auto next = std::make_unique<int[]>(fst.nstates);
        std::fill_n(rstates.get(), fst.nstates, -1);
        std::fill_n(next.get(), fst.nstates, -1);
        rstates[0] = 0;

        int position = 0;
        for (; fst.string[position] != '\0'; ++position)
        {
            if (!step(fst, position, rstates.get(), next.get()))
                return false;
            rstates.swap(next);
        }
        return rstates[fst.nstates - 1] == position;
    }
}
