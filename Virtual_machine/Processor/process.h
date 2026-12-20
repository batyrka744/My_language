#pragma once
#include "../hnik.h"
#include <sys/types.h>
#include <sys/stat.h>
#include "exec_functs.h"

//----------------------------------------------- CONSTS -----------------------------------------------

#define COMMAND_LENGTH 64
#define STACK_CAPACITY 10
#define RECURSION_DEEPTH 10
#define MAX_MEMORY_SIZE 100000

#define DIAMETR 21
#define DUMP_MEMORY_FILE stdout

#define YES 1
#define NO 0

#define FILE_LOG "Dumps/proc_dump.txt"

#define STACK_DEBUG


static const char* before_ass = "back.asm";
static const char* after_ass = "Virtual_machine//Processor//bytecode.txt";

//-------------------------------------------- STRUCTURES -----------------------------------------------

struct processor {
    stack_t stk;
    stack_t ret_stk;

    StackElem_t* code;
    size_t buffer_size;
    int pc; 

    StackElem_t* memory;
    size_t memory_size;

    StackElem_t registers[NUM_REGIST]; 
};

typedef void (*command_func_t)(struct processor* v_m, size_t* breakflag, errors* err);

struct CommandHandler {
    const char* name;

    commands opcode;
    command_func_t func;

    int has_arg;
};


//--------------------------------------------- FUNCTION DECLARATIONS ---------------------------------

char* ReadFromFile(const char* name, size_t* out_size);

StackElem_t* lf_buffer(const char* name, size_t* buffer_size);

void ReadFromBuffer(processor* v_m);

void CodeDump(processor* v_m, FILE* file);

void clean_file(void);

const char* CommandName(int command, size_t* arg_flag);

void execution(processor* v_m, int command, size_t* break_flag, errors* err);

void DestroyIntel(processor* intel);

void InitIntel(processor* v_m);

const CommandHandler* find_command_handler(int command);

//------------------------------------------ ARRAY WITH COMMANDS ----------------------------------------------

static const CommandHandler command_table[] = {
    {"PUSH", PUSH, exec_push, YES       },
    {"PUSHr", PUSHr, exec_push_r, YES   },
    {"POP",  POP,  exec_pop, YES        },
    {"HLT",  HLT,  exec_hlt, NO         }, 
    {"ADD",  ADD,  exec_add, NO         },
    {"SUB",  SUB,  exec_sub, NO         },
    {"MUL",  MUL,  exec_mul, NO         },
    {"IN",   IN,   exec_in, NO          },

    {"JA",   JA,   exec_ja, YES         },
    {"JB",   JB,   exec_jb, YES         },

    {"DIV",  DIV,  exec_div, NO         },
    {"OUT",  OUT,  exec_out, NO         },
    
    {"CALL", CALL, exec_call, YES       },
    {"RET",  RET,  exec_ret, NO         },  

    {"PUSHm", PUSHm, exec_push_m, YES   },
    {"POPm", POPm, exec_pop_m, YES      },
    {"DMP", DMP, exec_dmp, NO           },
    {"PUSHmr", PUSHmr, exec_push_mr, YES},
    {"POPmr", POPmr, exec_pop_mr, YES   },

    {"SQRT", SQRT, exec_sqrt, NO        },

    {"JMP",  JMP,  exec_jmp, YES        },
    {"JAE",  JAE,  exec_jae, YES        },
    {"JBE",  JBE,  exec_jbe, YES        },
    {"JE",   JE,   exec_je, YES         },
    {"JNE",  JNE,  exec_jne, YES        },
};