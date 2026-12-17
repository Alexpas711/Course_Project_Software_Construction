#pragma once
#include <string>

#define LEXEMA_FIXSIZE 1
#define LT_MAXSIZE 4096
#define LT_TI_NULLIDX -1

#define LEX_FUNCTION    'f'
#define LEX_DECLARE     'd'
#define LEX_RETURN      'r'
#define LEX_OUT         'o'
#define LEX_PRINT       LEX_OUT     
#define LEX_INP         'n'
#define LEX_LOOP        'w'
#define LEX_CHOOSE      'c'
#define LEX_SWITCH      's'
#define LEX_ELSE        'e'
#define LEX_MAIN        'm'


#define LEX_ID          'i'
#define LEX_LITERAL     'l'


#define LEX_TYPE_INT    'z'
#define LEX_TYPE_STR    't'
#define LEX_TYPE_BOOL   'b'
#define LEX_TYPE_CHAR   'h'


#define LEX_PLUS        '+'
#define LEX_MINUS       '-'
#define LEX_STAR        '*'
#define LEX_DIRSLASH    '/'
#define LEX_EQUALS      '='
#define LEX_LESS        '<'
#define LEX_GREATER     '>'
#define LEX_EQ          'q'
#define LEX_NE          'x'
#define LEX_LE          'k'
#define LEX_GE          'g'
#define LEX_NOT         '!'
#define LEX_AND         '&'
#define LEX_OR          '|'


#define LEX_LEFTBRACKET  '['
#define LEX_RIGHTBRACKET ']'
#define LEX_LEFTHESIS    '('
#define LEX_RIGHTHESIS   ')'
#define LEX_COMMA        ','
#define LEX_SEMICOLON    ';'
#define LEX_COLON        ':'

#define LEX_AT          '@'
#define LEX_FILL        '#'
#define LEX_END         '$'

namespace LT
{
    struct Entry
    {
        char lexema;
        int sn;                         
        int idxTi = LT_TI_NULLIDX;      
        int arity = 0;                  
        int col = 0;                    
        std::string text;               
        int scope = LT_TI_NULLIDX;      
    };

    struct LexTable
    {
        int maxsize = 0;
        int size = 0;
        Entry* table = nullptr;
    };

    LexTable Create(int size);
    void Add(LexTable& lextable, Entry entry);
    Entry GetEntry(LexTable& lextable, int n);
    void Delete(LexTable& lextable);
};
