#pragma once
#include <string>
#include <vector>

#define ID_MAXSIZE      12          
#define TI_MAXSIZE      4096
#define TI_INT_DEFAULT  0
#define TI_INT_MAX      32767      
#define TI_NULLIDX      -1
#define TI_STR_MAXSIZE  255        

namespace IT
{

    enum IDDATATYPE { UNDEF = 0, INT = 1, STR = 2, BOOL = 3, CHAR = 4 };

  
    enum IDTYPE { V = 1, F = 2, P = 3, L = 4 };

    struct Value
    {
        int vint = TI_INT_DEFAULT;  
        std::string vstr;           
    };

    struct Entry
    {
        int idxfirstLE = TI_NULLIDX;    
        std::string id;                 
        std::string scope;             
        int scopeFunction = TI_NULLIDX; 
        IDDATATYPE iddatatype = UNDEF;  
        IDTYPE idtype = V;
        Value value;                    

        
        bool isProcedure = false;       
        bool isLib = false;             
        std::vector<IDDATATYPE> params; 
    };

    struct IdTable
    {
        int maxsize = 0;
        int size = 0;
        Entry* table = nullptr;
    };

    IdTable Create(int size);
    void Add(IdTable& idtable, const Entry& entry, int line = -1, int col = -1);
    Entry GetEntry(IdTable& idtable, int n);
    int IsId(IdTable& idtable, const std::string& id);                  
    int FindLiteral(const IdTable& idtable, const std::string& spelling);
    void Delete(IdTable& idtable);
};
