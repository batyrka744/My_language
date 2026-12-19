#pragma once

#include "../my_lib.h"

#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>

//--------------------------------------------- MACROSES --------------------------------

#define LANG_DEBUG

#ifdef LANG_DEBUG
#define ON_DEBUG(...) __VA_ARGS__
#else
#define ON_DEBUG(...)
#endif

#define _NUM(val) NewNum(val)
#define _0 NewNum(0)
#define _1 NewNum(1)

#define _VAR(name, vars) NewVar(name, vars)

#define _ADD(L, R) NewOp(ADD, L, R)
#define _SUB(L, R) NewOp(SUB, L, R)
#define _MUL(L, R) NewOp(MUL, L, R)
#define _DIV(L, R) NewOp(DIV, L, R)

#define MAX_VARS 500
#define LEN 256
#define NOT_FOUNDED -1
#define MAX_TREE_NODES 1000
#define READ_FILE "code.txt"

//----------------------------------------- ENUMS/STRUCTS/GLOBALS/TYPEDEFS ----------------------------------------

typedef double var_t;


enum errors {
    ERR_OK = 0, 
    ERR_NULL_PTR = 1, 
    ERR_NO_MEMORY = 2, 
    ERR_TREE_CYCLE = 3, 
    ERR_INVALID_CHILDREN = 4,
    ERR_BAD_VAR_IDX = 5,
    ERR_UNKNOWN_NODE_TYPE = 6,
    ERR_NOT_DESTROYED = 7,
    ERR_WRONG_CAPACITY = 8
};

enum node_type {NUM = 1, VAR = 2, OP = 3};

//---------------- OP TYPE ------------

enum op_priority {
    PRIO_NONE = 0,
    PRIO_ADD = 1,
    PRIO_MUL = 2,
    PRIO_POW = 3,
    PRIO_FUNC = 4
};

enum op_type {
    NO_OP = 0, 

    ADD = 1, 
    SUB = 2, 
    MUL = 3, 
    DIV = 4, 

    SQRT = 5,
    POWER = 6,
    LN = 7,
    LOG = 8,

    FACT = 9,
    SGN = 10,
    ABS = 11,

    SIN = 12,
    COS = 13,
    TG = 14,
    CTG = 15,

    ARCSIN = 16, 
    ARCCOS = 17,
    ARCTG = 18,
    ARCCTG = 19,

    SH = 20,
    CH = 21,
    TH = 22,
    CTH = 23,

    ARCSH = 24,
    ARCCH = 25,
    ARCTH = 26,
    ARCCTH = 27,

    MOD = 28,

    OP_IF = 29,
    OP_WHILE = 30,
    OP_ASSIGN = 31,
    OP_IN = 32,
    OP_OUT = 33,

    OP_LPAREN = 34,
    OP_RPAREN = 35,
    OP_LBRACE = 36,
    OP_RBRACE = 37,
    OP_SEMI = 38,
    OP_END = 39,
    OP_300 = 40,

    OP_ELSE = 41,
    OP_BREAK = 42,
    OP_DOUBLE = 43,
    OP_FUNC = 44,
    OP_MAIN = 45,
    OP_CALL = 46,
    OP_RET = 47,
    OP_COMMA = 48,

    OP_JE = 49,
    OP_JNE = 50,
    OP_JA = 51,
    OP_JAE = 52,
    OP_JB = 53,
    OP_JBE = 54
};

struct op_info {
    op_type type;
    const char* name;
};

static const op_info OP_TABLE[] = {
    {NO_OP,     ""                            },
    {ADD,       "+"                           },
    {SUB,       "-"                           },
    {MUL,       "*"                           },
    {DIV,       "/"                           },
    {SQRT,      "anal"                        },
    /*{POWER,     "dick"                        },

    {MOD,       "mod"                         },

    {LN,        "ln"                          },
    {LOG,       "log"                         },
    {FACT,      "fact"                        },
    {SGN,       "sgn"                         },
    {ABS,       "abs"                         },

    {SIN,       "flex"                        },
    {COS,       "pose"                        }, 
    {TG,        "tg"                          },
    {CTG,       "ctg"                         },
    {ARCSIN,    "arcsin"                      },
    {ARCCOS,    "arccos"                      },
    {ARCTG,     "arctg"                       },
    {ARCCTG,    "arcctg"                      },

    {SH,        "sh"                          },
    {CH,        "ch"                          },
    {TH,        "th"                          },
    {CTH,       "cth"                         },
    {ARCSH,     "arcsh"                       },
    {ARCCH,     "arcch"                       },
    {ARCTH,     "arcth"                       },
    {ARCCTH,    "arccth"                      },  */

    {OP_IF,     "boss_of_this_gym"            },
    {OP_WHILE,  "dungeon_master"              },
    {OP_ASSIGN, "slap"                        },
    {OP_IN,     "sucking"                     },
    {OP_OUT,    "oh_yes_sir"                  },

    {OP_LPAREN, "("                           },
    {OP_RPAREN, ")"                           },
    {OP_LBRACE, "enter_club"                  },
    {OP_RBRACE, "two_blocks_down"             },
    {OP_SEMI,   "next_door"                   },
    {OP_END,    "$"                           },
    {OP_300,    "bucks_300"                   },

    {OP_ELSE,   "fuck_you"                    },
    {OP_BREAK,  "fisting_ass"                 },
    {OP_DOUBLE, "deep_dark_fantasy"           },
    {OP_MAIN,   "amazing_sex"                 },
    {OP_FUNC,   "fucking_slaves"              },
    {OP_CALL,   "stick_my_fingers_in_your_ass"},
    {OP_RET,    "cum"                         },
    {OP_COMMA,  ","                           },

    {OP_JA,     "<"                           },
    {OP_JAE,    "<="                          },
    {OP_JB,     ">"                           },
    {OP_JBE,    ">="                          },
    {OP_JE,     "=="                          },
    {OP_JNE,    "!="                          }
};

//-------------------------------------------------

struct un_val {
    node_type type;

    double num;
    ssize_t index;
    op_type op;
};

struct Node_t {
    Node_t* parent;

    un_val val;

    Node_t* left_son;
    Node_t* right_son;
};

struct VarTable {
    char** names;
    size_t size;
    size_t capacity;
};

struct LocalTable {
    size_t var_ids[MAX_VARS];
    size_t size;
};

struct Parser {
    char* buffer;
    size_t file_size;

    Node_t** tokens;
    size_t num_tokens;

    size_t pos;

    VarTable vars;
    Node_t* root;

    size_t loop_deepth;

    bool has_error;
    bool in_func;
};

//------------------------------------------- FUNCTIONS DECLARATION --------------------------------

errors VarTableInit(VarTable* table, size_t capacity);

errors VarTableDtor(VarTable* table);

errors AddVar(VarTable* table, const char* name, ssize_t* index);

Node_t* NewNode(un_val value, Node_t* left, Node_t* right);

Node_t* NewNum(double num);

Node_t* NewOp(op_type op, Node_t* left, Node_t* right);

Node_t* NewVar(const char* name, VarTable* vars);

errors DeleteNode(Node_t* node);

errors DestroyBranch(Node_t* node);

errors NodeVerify(const Node_t* node, const VarTable* vars, size_t* visited);

errors LangVerify(const Parser* parser);

ssize_t find_op_by_type(op_type type);

ssize_t find_op_by_name(const char* name);

Node_t* ReplaceWithSon(Node_t* node, Node_t* alive, bool* changed);

Node_t* ReplaceWithNum(Node_t* node, double num, bool* changed);

Node_t* SimpleOp(Node_t* node, bool* changed);

Node_t* ConstFold(Node_t* node, bool* changed);

Node_t* Simplify(Node_t* root);

Node_t* SimplifyNode(Node_t* node, bool* changed);

double CountOpTree(const Node_t* node, ssize_t var_idx, double x0);

double CountVal(const Node_t* node, ssize_t var_idx, double x0);

void init_project(Parser* project);

void destroy_project(Parser* project);

char* ReadFromFile(const char* name, size_t* out_size);

size_t FindVar(VarTable* vars,  const char* name);

ssize_t FindLocalVar(const LocalTable* table, size_t var_idx);

void CollectLocals(Node_t* node, LocalTable* table);
