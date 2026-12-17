#include "stdafx.h"
#include "IT.h"

namespace IT
{
    IdTable Create(int size)
    {
        if (size <= 0)
            throw ERROR_THROW(17);
        IdTable idtable;
        idtable.maxsize = size;
        idtable.size = 0;
        idtable.table = new Entry[size];
        return idtable;
    }

    void Add(IdTable& idtable, const Entry& entry, int line, int col)
    {
        if (idtable.size >= idtable.maxsize)
            throw ERROR_THROW_IN(120, line, col);
        idtable.table[idtable.size++] = entry;
    }

    Entry GetEntry(IdTable& idtable, int n)
    {
        if (n >= 0 && n < idtable.size)
            return idtable.table[n];
        Entry invalid;
        return invalid;
    }

    int IsId(IdTable& idtable, const std::string& id)
    {
        for (int i = 0; i < idtable.size; i++)
            if (idtable.table[i].id == id && idtable.table[i].idtype != L)
                return i;
        return TI_NULLIDX;
    }

    int FindLiteral(const IdTable& idtable, const std::string& spelling)
    {
        for (int i = 0; i < idtable.size; i++)
        {
            const Entry& e = idtable.table[i];
            if (e.idtype == L && e.id == spelling)
                return i;
        }
        return TI_NULLIDX;
    }

    void Delete(IdTable& idtable)
    {
        delete[] idtable.table;
        idtable.table = nullptr;
        idtable.size = 0;
        idtable.maxsize = 0;
    }
}
