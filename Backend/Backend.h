#include "../Common/Tree_cmds.h"
#include "../Common/Lang_dump.h"

#define COMP_L CompileNode(node->left_son, asm_file, label_cnt) //only for CompileOp()!!!
#define COMP_R CompileNode(node->right_son, asm_file, label_cnt) //only for CompileOp()!!!



void CompileToAsm(Parser* parser, const char* asm_file);

void CompileNode(Node_t* node, FILE* asm_file, size_t* label_cnt);

void CompileOp(Node_t* node, FILE* asm_file, size_t* label_cnt);
