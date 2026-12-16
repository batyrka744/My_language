#include "Backend.h"

void CompileToAsm(Parser* parser, const char* asm_file) {
    //ASSERT_OK(parser);
    my_assert(asm_file,);

    FILE* file = fopen(asm_file, "w");
    my_assert(file,);

    size_t label_cnt = 0;

    CompileNode(parser->root, file, &label_cnt);


    fprintf(file, "HLT\n");
    fclose(file);
}

void CompileNode(Node_t* node, FILE* asm_file, size_t* label_cnt) {
    my_assert(asm_file,);
    my_assert(label_cnt,);

    if (!node) 
        return;

    switch(node->val.type) {

        case NUM:
            fprintf(asm_file, "PUSH %lg\n", node->val.num);
            break;

        case VAR:
            fprintf(asm_file, "PUSH [%zd]\n", node->val.index);
            break;

        case OP:
            CompileOp(node, asm_file, label_cnt);
            break;

        default:
            CHECK_POINT;
            break;
    }   
}

void CompileOp(Node_t* node, FILE* asm_file, size_t* label_cnt) {
    my_assert(node,);
    my_assert(asm_file,);
    my_assert(label_cnt,);

    switch(node->val.op) {

        case OP_IN:
            fprintf(asm_file, "IN\nPOP [%zd]\n", node->left_son->val.index);
            break;

        case OP_OUT:
            fprintf(asm_file, "PUSH [%zd]\nOUT\n", node->left_son->val.index);
            break;


        case ADD:
            COMP_L;
            COMP_R;
            fprintf(asm_file, "ADD\n");
            break;

        case SUB:
            COMP_L;
            COMP_R;
            fprintf(asm_file, "SUB\n");
            break;

        case MUL:
            COMP_L;
            COMP_R;
            fprintf(asm_file, "MUL\n");
            break;

        case DIV:
            COMP_L;
            COMP_R;
            fprintf(asm_file, "DIV\n");
            break;

        case SQRT:
            COMP_L;
            fprintf(asm_file, "SQRT\n");
            break;


        case OP_ASSIGN:
            COMP_R;
            fprintf(asm_file, "POP [%zd]\n", node->right_son->val.index);
            break;

        case OP_IF:
            (*label_cnt)++;
            COMP_L;
            fprintf(asm_file, "PUSH 0\n");
            fprintf(asm_file, "JNE IF%zu\n", *label_cnt);

            fprintf(asm_file, "IF%zu:\n", *label_cnt);
            COMP_R;
            break;

        case OP_WHILE:
            (*label_cnt)++;
            COMP_L;
            fprintf(asm_file, "PUSH 0\n");
            fprintf(asm_file, "JNE WHILE%zu\n", *label_cnt);

            fprintf(asm_file, "WHILE%zu:\n", *label_cnt);
            COMP_R;

            COMP_L;
            fprintf(asm_file, "PUSH 0\n");
            fprintf(asm_file, "JNE WHILE%zu\n", *label_cnt);
            break;

        case OP_SEMI:
            COMP_L;
            COMP_R;
            break;

        default:
            printf("UNKNOWN OP TO ASS: %d", node->val.op);
            CHECK_POINT
            break;
    }
}