#include "../Common/Tree_cmds.h"
#include "../Common/Lang_dump.h"

#define COMP_L(cur_loop_id) CompileNode(node->left_son, vars, cur_table, asm_file, label_cnt, cur_loop_id) //only for CompileOp()!!!
#define COMP_R(cur_loop_id) CompileNode(node->right_son, vars, cur_table, asm_file, label_cnt, cur_loop_id) //only for CompileOp()!!!



void CompileToAsm(Parser* parser, const char* asm_file);

void CompileNode(Node_t* node, VarTable* vars, LocalTable* cur_table, FILE* asm_file, size_t* label_cnt, size_t cur_loop_id);

void CompileOp(Node_t* node, VarTable* vars, LocalTable* cur_table, FILE* asm_file, size_t* label_cnt, size_t cur_loop_id);

void PopParams(Node_t* node, FILE* asm_file, const LocalTable* table);

const char* CompName(op_type oper);
