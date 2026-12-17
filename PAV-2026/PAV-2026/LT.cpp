#include "stdafx.h"
#include "LT.h"

namespace LT
{
    LexTable Create(int size)
    {
        LexTable lextable;
        if (size > 0)
        {
            lextable.maxsize = size;
            lextable.size = 0;

            lextable.table = new Entry[static_cast<std::size_t>(size) + 1];
            return lextable;
        }
        throw ERROR_THROW(16);
    }

    void Add(LexTable& lextable, Entry entry)
    {
        if (lextable.size > lextable.maxsize ||
            (lextable.size == lextable.maxsize && entry.lexema != LEX_END))
            throw ERROR_THROW_IN(119, entry.sn, entry.col);
        lextable.table[lextable.size++] = entry;
    }

    Entry GetEntry(LexTable& lextable, int n)
    {
        if (n >= 0 && n < lextable.size)
            return lextable.table[n];
        Entry invalid;
        invalid.lexema = ' ';
        invalid.sn = -1;
        invalid.col = -1;
        return invalid;
    }

    void Delete(LexTable& lextable)
    {
        delete[] lextable.table;
        lextable.table = nullptr;
        lextable.maxsize = 0;
        lextable.size = 0;
    }
}
