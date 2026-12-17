#include "stdafx.h"
#include "GRB.h"
#include <cstdarg>

namespace GRB
{
    Rule::Chain::Chain(short psize, GRBALPHABET s, ...)
    {
        size = psize;
        nt = new GRBALPHABET[size];
        va_list args;
        va_start(args, s);
        nt[0] = s;
        for (short i = 1; i < size; ++i)
        {
            nt[i] = (GRBALPHABET)va_arg(args, int);
        }
        va_end(args);
    }

    char* Rule::Chain::getCChain(char* b)
    {
        for (int i = 0; i < size; i++)
        {
            b[i] = alphabet_to_char(nt[i]);
        }
        b[size] = 0x00;
        return b;
    }

    Rule::Rule(GRBALPHABET pnn, int piderror, short psize, Chain c, ...)
    {
        nn = pnn;
        iderror = piderror;
        size = psize;
        chains = new Chain[size];
        chains[0] = c;
        va_list args;
        va_start(args, c);
        for (int i = 1; i < size; i++)
        {
            chains[i] = va_arg(args, Chain);
        }
        va_end(args);
    }

    char* Rule::getCRule(char* b, short nchain)
    {
        char bchain[200];
        b[0] = Chain::alphabet_to_char(nn);
        b[1] = '-';
        b[2] = '>';
        b[3] = 0x00;
        chains[nchain].getCChain(bchain);
        strcat_s(b, 205, bchain);
        return b;
    }

    short Rule::getNextChain(GRBALPHABET t, Rule::Chain& pchain, short j)
    {
        short rc = -1;
        const short first = j;
        while (j < size && (chains[j].size == 0 || chains[j].nt[0] != t))
        {
            ++j;
        }
        
        if (j == size && first == 0 && size > 0 && chains[size - 1].size == 0)
            j = size - 1;
        rc = (j < size ? j : -1);
        if (rc >= 0)
        {
            pchain = chains[rc];
        }
        return rc;
    }

    Greibach::Greibach(GRBALPHABET pstartN, GRBALPHABET pstbottomT, short psize, Rule r, ...)
    {
        startN = pstartN;
        stbottomT = pstbottomT;
        size = psize;
        rules = new Rule[size];
        rules[0] = r;
        va_list args;
        va_start(args, r);
        for (int i = 1; i < size; i++)
        {
            rules[i] = va_arg(args, Rule);
        }
        va_end(args);
    }

    short Greibach::getRule(GRBALPHABET pnn, Rule& prule)
    {
        short rc = -1;
        short k = 0;
        while (k < size && rules[k].nn != pnn)
        {
            k++;
        }
        if (k < size)
        {
            prule = rules[k];
            rc = k;
        }
        return rc;
    }

    Rule Greibach::getRule(short n)
    {
        Rule rc;
        if (n < size)
        {
            rc = rules[n];
        }
        return rc;
    }

    int Rule::getTerminalError(const Chain& chain, int position) const
    {
        const auto expected = chain.nt[position];
        if (position == 0 || !Chain::isT(expected))
            return iderror;
        if (expected == LEX_SEMICOLON)
            return 213;

        const auto first = chain.nt[0];
        switch (nn)
        {
        case -'S':
            return 204;
        case -'J':
            return 211;
        case -'N':
        case -'B':
            switch (first)
            {
            case LEX_DECLARE:
                if (expected == LEX_ID)
                    return 205;
                return expected == LEX_EQUALS ? 213 : 206;
            case LEX_ID:
                return expected == LEX_RIGHTHESIS ? 227 : 215;
            case LEX_INP:
                return 217;
            case LEX_LOOP:
                return expected == LEX_LEFTBRACKET ? 214 : 218;
            case LEX_CHOOSE:
                return 219;
            case LEX_SWITCH:
                return expected == LEX_LEFTBRACKET ? 222 : 221;
            }
            break;
        case -'F':
        case -'P':
            return expected == LEX_RIGHTHESIS || expected == LEX_COMMA ? 209 : 208;
        case -'E':
        case -'W':
        case -'U':
            return 228;
        case -'Q':
        case -'C':
            if (first == LEX_ELSE)
                return 225;
            if (expected == LEX_RIGHTHESIS)
                return 228;
            return expected == LEX_COLON ? 226 : 214;
        case -'D':
            if (first == LEX_ELSE)
                return 225;
            break;
        case -'L':
            return 214;
        }
        return iderror;
    }

    Greibach getGreibach()
    {
#define NS(n) Rule::Chain::N(n)
#define TS(n) Rule::Chain::T(n)

        static const Greibach grammar(
            NS('S'), TS('~'), 18,

            Rule(NS('S'), GRB_ERROR_SERIES + 0, 2, // начало программы
                Rule::Chain(5, TS('f'), NS('J'), TS('['), NS('B'), NS('S')),
                Rule::Chain(1, TS('$'))
            ),

           
            Rule(NS('J'), GRB_ERROR_SERIES + 3, 2, // заголовок подпрограммы
                Rule::Chain(3, TS('m'), TS('('), TS(')')),
                Rule::Chain(2, TS('i'), NS('T'))
            ),

           
            Rule(NS('T'), GRB_ERROR_SERIES + 10, 4, // тип результата и параметры
                Rule::Chain(2, TS('('), NS('F')),
                Rule::Chain(3, TS(LEX_TYPE_INT), TS('('), NS('F')),
                Rule::Chain(3, TS(LEX_TYPE_BOOL), TS('('), NS('F')),
                Rule::Chain(3, TS(LEX_TYPE_CHAR), TS('('), NS('F'))
            ),

            Rule(NS('N'), GRB_ERROR_SERIES + 12, 11, // инструкции внутри блока
                Rule::Chain(1, TS(']')),
                Rule::Chain(5, TS('i'), TS('='), NS('E'), TS(';'), NS('N')),
                Rule::Chain(5, TS('i'), TS('('), TS(')'), TS(';'), NS('N')),
                Rule::Chain(5, TS('i'), TS('('), NS('W'), TS(';'), NS('N')),
                Rule::Chain(4, TS('r'), NS('E'), TS(';'), NS('N')),
                Rule::Chain(3, TS('r'), TS(';'), NS('N')),
                Rule::Chain(4, TS('o'), NS('E'), TS(';'), NS('N')),
                Rule::Chain(4, TS('n'), TS('i'), TS(';'), NS('N')),
                Rule::Chain(7, TS('w'), TS('('), NS('E'), TS(')'), TS('['), NS('N'), NS('N')),
                Rule::Chain(4, TS('c'), TS('['), NS('Q'), NS('N')),
                Rule::Chain(7, TS('s'), TS('('), NS('E'), TS(')'), TS('['), NS('I'), NS('N'))
            ),

            Rule(NS('B'), GRB_ERROR_SERIES + 12, 19, // тело подпрограммы
                Rule::Chain(5, TS('d'), TS('i'), TS(LEX_TYPE_INT), TS(';'), NS('B')),
                Rule::Chain(7, TS('d'), TS('i'), TS(LEX_TYPE_INT), TS('='), NS('E'), TS(';'), NS('B')),
                Rule::Chain(5, TS('d'), TS('i'), TS(LEX_TYPE_STR), TS(';'), NS('B')),
                Rule::Chain(7, TS('d'), TS('i'), TS(LEX_TYPE_STR), TS('='), NS('E'), TS(';'), NS('B')),
                Rule::Chain(5, TS('d'), TS('i'), TS(LEX_TYPE_BOOL), TS(';'), NS('B')),
                Rule::Chain(7, TS('d'), TS('i'), TS(LEX_TYPE_BOOL), TS('='), NS('E'), TS(';'), NS('B')),
                Rule::Chain(5, TS('d'), TS('i'), TS(LEX_TYPE_CHAR), TS(';'), NS('B')),
                Rule::Chain(7, TS('d'), TS('i'), TS(LEX_TYPE_CHAR), TS('='), NS('E'), TS(';'), NS('B')),
                Rule::Chain(1, TS(']')),
                Rule::Chain(5, TS('i'), TS('='), NS('E'), TS(';'), NS('N')),
                Rule::Chain(5, TS('i'), TS('('), TS(')'), TS(';'), NS('N')),
                Rule::Chain(5, TS('i'), TS('('), NS('W'), TS(';'), NS('N')),
                Rule::Chain(4, TS('r'), NS('E'), TS(';'), NS('N')),
                Rule::Chain(3, TS('r'), TS(';'), NS('N')),
                Rule::Chain(4, TS('o'), NS('E'), TS(';'), NS('N')),
                Rule::Chain(4, TS('n'), TS('i'), TS(';'), NS('N')),
                Rule::Chain(7, TS('w'), TS('('), NS('E'), TS(')'), TS('['), NS('N'), NS('N')),
                Rule::Chain(4, TS('c'), TS('['), NS('Q'), NS('N')),
                Rule::Chain(7, TS('s'), TS('('), NS('E'), TS(')'), TS('['), NS('I'), NS('N'))
            ),

            Rule(NS('E'), GRB_ERROR_SERIES + 16, 6, // полное выражение
                Rule::Chain(3, TS('i'), NS('H'), NS('M')),
                Rule::Chain(2, TS('0'), NS('M')),
                Rule::Chain(2, TS('l'), NS('M')),
                Rule::Chain(4, TS('('), NS('E'), TS(')'), NS('M')),
                Rule::Chain(3, TS(LEX_NOT), NS('U'), NS('M')),
                Rule::Chain(3, TS(LEX_MINUS), NS('U'), NS('M'))
            ),

            Rule(NS('U'), GRB_ERROR_SERIES + 16, 6, // операнд унарной операции
                Rule::Chain(2, TS(LEX_ID), NS('H')),
                Rule::Chain(1, TS(GRB::IntegerLiteral)),
                Rule::Chain(1, TS(LEX_LITERAL)),
                Rule::Chain(3, TS(LEX_LEFTHESIS), NS('E'), TS(LEX_RIGHTHESIS)),
                Rule::Chain(2, TS(LEX_NOT), NS('U')),
                Rule::Chain(2, TS(LEX_MINUS), NS('U'))
            ),

            Rule(NS('M'), GRB_ERROR_SERIES + 16, 13, // операция и правый операнд
                Rule::Chain(2, TS('+'), NS('E')),
                Rule::Chain(2, TS('-'), NS('E')),
                Rule::Chain(2, TS('*'), NS('E')),
                Rule::Chain(2, TS('/'), NS('E')),
                Rule::Chain(2, TS(LEX_EQ), NS('E')),
                Rule::Chain(2, TS(LEX_NE), NS('E')),
                Rule::Chain(2, TS('<'), NS('E')),
                Rule::Chain(2, TS('>'), NS('E')),
                Rule::Chain(2, TS(LEX_LE), NS('E')),
                Rule::Chain(2, TS(LEX_GE), NS('E')),
                Rule::Chain(2, TS('&'), NS('E')),
                Rule::Chain(2, TS('|'), NS('E')),
                Rule::Chain()
            ),
            
            Rule(NS('F'), GRB_ERROR_SERIES + 7, 9, // начало списка параметров
                Rule::Chain(1, TS(')')),
                Rule::Chain(3, TS('i'), TS(LEX_TYPE_INT), TS(')')),
                Rule::Chain(4, TS('i'), TS(LEX_TYPE_INT), TS(','), NS('P')),
                Rule::Chain(3, TS('i'), TS(LEX_TYPE_STR), TS(')')),
                Rule::Chain(4, TS('i'), TS(LEX_TYPE_STR), TS(','), NS('P')),
                Rule::Chain(3, TS('i'), TS(LEX_TYPE_BOOL), TS(')')),
                Rule::Chain(4, TS('i'), TS(LEX_TYPE_BOOL), TS(','), NS('P')),
                Rule::Chain(3, TS('i'), TS(LEX_TYPE_CHAR), TS(')')),
                Rule::Chain(4, TS('i'), TS(LEX_TYPE_CHAR), TS(','), NS('P'))
            ),

           
            Rule(NS('P'), GRB_ERROR_SERIES + 7, 8, // продолжение списка параметров
                Rule::Chain(3, TS('i'), TS(LEX_TYPE_INT), TS(')')),
                Rule::Chain(4, TS('i'), TS(LEX_TYPE_INT), TS(','), NS('P')),
                Rule::Chain(3, TS('i'), TS(LEX_TYPE_STR), TS(')')),
                Rule::Chain(4, TS('i'), TS(LEX_TYPE_STR), TS(','), NS('P')),
                Rule::Chain(3, TS('i'), TS(LEX_TYPE_BOOL), TS(')')),
                Rule::Chain(4, TS('i'), TS(LEX_TYPE_BOOL), TS(','), NS('P')),
                Rule::Chain(3, TS('i'), TS(LEX_TYPE_CHAR), TS(')')),
                Rule::Chain(4, TS('i'), TS(LEX_TYPE_CHAR), TS(','), NS('P'))
            ),

            Rule(NS('W'), GRB_ERROR_SERIES + 27, 6, // выражение аргумента вызова
                Rule::Chain(4, TS('i'), NS('H'), NS('M'), NS('A')),
                Rule::Chain(3, TS('0'), NS('M'), NS('A')),
                Rule::Chain(3, TS('l'), NS('M'), NS('A')),
                Rule::Chain(5, TS('('), NS('E'), TS(')'), NS('M'), NS('A')),
                Rule::Chain(4, TS(LEX_NOT), NS('U'), NS('M'), NS('A')),
                Rule::Chain(4, TS(LEX_MINUS), NS('U'), NS('M'), NS('A'))
            ),

            Rule(NS('H'), GRB_ERROR_SERIES + 27, 3, // скобки вызова подпрограммы
                Rule::Chain(2, TS('('), TS(')')),
                Rule::Chain(2, TS('('), NS('W')),
                Rule::Chain()
            ),

            Rule(NS('A'), GRB_ERROR_SERIES + 27, 2, // продолжение списка аргументов
                Rule::Chain(1, TS(')')),
                Rule::Chain(2, TS(','), NS('W'))
            ),

            Rule(NS('Q'), GRB_ERROR_SERIES + 20, 6, // первая ветвь ch
                Rule::Chain(7, TS('i'), NS('H'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(6, TS('0'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(6, TS('l'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(8, TS('('), NS('E'), TS(')'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(7, TS(LEX_NOT), NS('U'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(7, TS(LEX_MINUS), NS('U'), NS('M'), TS(':'), TS('['), NS('N'), NS('C'))
            ),

            Rule(NS('C'), GRB_ERROR_SERIES + 20, 8, // продолжение конструкции ch
                Rule::Chain(1, TS(']')),
                Rule::Chain(5, TS('e'), TS(':'), TS('['), NS('N'), TS(']')),
                Rule::Chain(7, TS('i'), NS('H'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(6, TS('0'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(6, TS('l'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(8, TS('('), NS('E'), TS(')'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(7, TS(LEX_NOT), NS('U'), NS('M'), TS(':'), TS('['), NS('N'), NS('C')),
                Rule::Chain(7, TS(LEX_MINUS), NS('U'), NS('M'), TS(':'), TS('['), NS('N'), NS('C'))
            ),

            Rule(NS('I'), GRB_ERROR_SERIES + 23, 1, // целочисленная метка ветви sw
                Rule::Chain(2, TS('0'), NS('L'))
            ),

            Rule(NS('L'), GRB_ERROR_SERIES + 24, 2, // метки или блок ветви
                Rule::Chain(2, TS(','), NS('I')),
                Rule::Chain(4, TS(':'), TS('['), NS('N'), NS('D'))
            ),

            Rule(NS('D'), GRB_ERROR_SERIES + 23, 3, // продолжение конструкции sw
                Rule::Chain(1, TS(']')),
                Rule::Chain(5, TS('e'), TS(':'), TS('['), NS('N'), TS(']')),
                Rule::Chain(2, TS('0'), NS('L'))
            )
        );

#undef NS
#undef TS

        return grammar;
    }
}
