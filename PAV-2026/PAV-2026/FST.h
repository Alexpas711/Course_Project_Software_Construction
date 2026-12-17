#pragma once

namespace FST
{
    struct RELATION
    {
        char symbol;
        short nnode;

        RELATION(char c = '\0', short ns = 0);
    };

    struct NODE
    {
        short n_relation = 0;
        RELATION* relations = nullptr;

        NODE() = default;
        NODE(short n, RELATION rel, ...);
    };

    struct FST
    {
        const char* string;
        short nstates;
        const NODE* nodes;

        FST(const char* s, short ns, NODE n, ...);
        FST(const char* s, const FST& graph);
        ~FST();

        FST(const FST&) = delete;
        FST& operator=(const FST&) = delete;

    private:
        NODE* ownedNodes = nullptr;
    };

    bool execute(FST& fst);
}
