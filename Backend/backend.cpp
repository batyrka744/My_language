#include "Backend.h"

void CompileToAsm(Parser* parser, const char* asm_file) {
    my_assert(asm_file,);

    FILE* file = fopen(asm_file, "w");
    my_assert(file,);

    fprintf(file, "PUSH 0\nPOP BX\n");        //регистр для сдвига фрейма

    LocalTable global_table = {0};
    CollectLocals(parser->root, &global_table);

    size_t label_cnt = 0;
    CompileNode(parser->root, &parser->vars, &global_table, file, &label_cnt, 0);


    fprintf(file, "HLT\n");
    fclose(file);
}

void CompileNode(Node_t* node, VarTable* vars, LocalTable* cur_table, FILE* asm_file, size_t* label_cnt, size_t cur_loop_id) {
    my_assert(asm_file,);
    my_assert(vars,);
    my_assert(label_cnt,);
    
    if (!node) 
        return;

    switch(node->val.type) {

        case NUM:
            fprintf(asm_file, "PUSH %lg\n", node->val.num);
            break;

        case VAR: {
            ssize_t idx = FindLocalVar(cur_table, node->val.index);
            my_assert(idx != -1,);
            fprintf(asm_file, "PUSH [BX + %zd]\n", idx);
            break;
        }
        case OP:
            CompileOp(node, vars, cur_table, asm_file, label_cnt, cur_loop_id);
            break;

        default:
            CHECK_POINT;
            break;
    }   
}

void CompileOp(Node_t* node, VarTable* vars, LocalTable* cur_table, FILE* asm_file, size_t* label_cnt, size_t cur_loop_id) {
    my_assert(node,);
    my_assert(asm_file,);
    my_assert(label_cnt,);

    op_type oper = node->val.op;

    switch(oper) {

        case OP_IN: {
            ssize_t idx = FindLocalVar(cur_table, node->left_son->val.index);
            my_assert(idx != -1,);
            fprintf(asm_file, "IN\nPOP [BX + %zd]\n", idx);
            break;
        }

        case OP_OUT:
            COMP_L(cur_loop_id);
            fprintf(asm_file, "OUT\n");
            break;


        case ADD:
            COMP_L(cur_loop_id);
            COMP_R(cur_loop_id);
            fprintf(asm_file, "ADD\n");
            break;

        case SUB:
            COMP_L(cur_loop_id);
            COMP_R(cur_loop_id);
            fprintf(asm_file, "SUB\n");
            break;

        case MUL:
            COMP_L(cur_loop_id);
            COMP_R(cur_loop_id);
            fprintf(asm_file, "MUL\n");
            break;

        case DIV:
            COMP_L(cur_loop_id);
            COMP_R(cur_loop_id);
            fprintf(asm_file, "DIV\n");
            break;

        case SQRT:
            COMP_L(cur_loop_id);
            fprintf(asm_file, "SQRT\n");
            break;

        case OP_JA:
        case OP_JB:
        case OP_JE:
        case OP_JAE:
        case OP_JBE:
        case OP_JNE: {
            char comp[LEN] = "";
            strcpy(comp, CompName(oper));
            
            size_t id = (*label_cnt)++;
            COMP_L(cur_loop_id);
            COMP_R(cur_loop_id);
            fprintf(asm_file, "SUB\nPUSH 0\n");
            
            fprintf(asm_file, "%s YES_%zu\n", comp, id);
            fprintf(asm_file, "PUSH 0\n", id);
            fprintf(asm_file, "JMP END_COMP_%zu\n", id);

            fprintf(asm_file, "YES_%zu:\n", id);
            fprintf(asm_file, "PUSH 1\n");
            fprintf(asm_file, "JMP END_COMP_%zu\n", id);

            fprintf(asm_file, "END_COMP_%zu:\n", id);
            break;
        }

        case OP_ASSIGN: {
            ssize_t idx = FindLocalVar(cur_table, node->left_son->val.index);
            my_assert(idx != -1,);

            COMP_R(cur_loop_id);
            fprintf(asm_file, "POP [BX + %zd]\n", idx);
            break;
        }

        case OP_IF: {
            size_t id = (*label_cnt)++;
            COMP_L(cur_loop_id);
            fprintf(asm_file, "PUSH 0\n");

            if (node->right_son->val.type == OP && node->right_son->val.op == OP_ELSE) {

                fprintf(asm_file, "JAE ELSE_%zu\n", id);
                CompileNode(node->right_son->left_son, vars, cur_table, asm_file, label_cnt, cur_loop_id);
                fprintf(asm_file, "JMP IF_END_%zu\n", id);

                fprintf(asm_file, "ELSE_%zu:\n", id);
                CompileNode(node->right_son->right_son, vars, cur_table, asm_file, label_cnt, cur_loop_id);
                fprintf(asm_file, "IF_END_%zu:\n", id);
                
            } else {
                fprintf(asm_file, "JAE IF_END_%zu\n", id);
                COMP_R(cur_loop_id);
                fprintf(asm_file, "IF_END_%zu:\n", id);
            }
            break;
        }

        case OP_WHILE: {
            size_t id = (*label_cnt)++;
            fprintf(asm_file, "WHILE_START_%zu:\n", id);
            COMP_L(id);

            fprintf(asm_file, "PUSH 0\n");
            fprintf(asm_file, "JAE WHILE_END_%zu\n", id);

            COMP_R(id);
            fprintf(asm_file, "JMP WHILE_START_%zu\n", id);
            fprintf(asm_file, "WHILE_END_%zu:\n", id);
            
            break;
        }

        case OP_BREAK:
            fprintf(asm_file, "JMP WHILE_END_%zu\n", cur_loop_id);
            break;

        case OP_SEMI:
            COMP_L(cur_loop_id);
            COMP_R(cur_loop_id);
            break;

        case OP_FUNC: {
            fprintf(asm_file, "JMP FUNC_END_%zd\n", node->left_son->val.index);
            fprintf(asm_file, "FUNC_START_%zd:\n", node->left_son->val.index);

            LocalTable func_table = {0};
            CollectLocals(node->left_son->left_son, &func_table);
            CollectLocals(node->right_son, &func_table);

            PopParams(node->left_son->left_son, asm_file, &func_table);
            CompileNode(node->right_son, vars, &func_table, asm_file, label_cnt, 0);

            fprintf(asm_file, "RET\n");
            fprintf(asm_file, "FUNC_END_%zd:\n", node->left_son->val.index);
            break;
        }
            
        case OP_COMMA:
            COMP_L(cur_loop_id);
            COMP_R(cur_loop_id);
            break;

        case OP_CALL:
            COMP_R(cur_loop_id);

            fprintf(asm_file, "PUSH BX\nPUSH %zu\nADD\nPOP BX\n", cur_table->size);    //увеличиваем из-за вызова функции
            fprintf(asm_file, "CALL FUNC_START_%zd\n", node->left_son->val.index);
            fprintf(asm_file, "PUSH BX\nPUSH %zu\nSUB\nPOP BX\n", cur_table->size);    //уменьшаем регистр

            break;

        case OP_RET:
            COMP_L(cur_loop_id);
            fprintf(asm_file, "RET\n");
            break;

        default:
            printf("UNKNOWN OP TO ASS: %d\n", node->val.op);
            CHECK_POINT
            break;
    }
}

const char* CompName(op_type oper) {
    switch(oper) {

        case OP_JA:
            return "JA";

        case OP_JAE:
            return "JAE";

        case OP_JB:
            return "JB";

        case OP_JBE:
            return "JBE";

        case OP_JE:
            return "JE";

        case OP_JNE:
            return "JNE";

        default:
            CHECK_POINT;
            return NULL;

    }
}

//раскладывает аргументы по локальным переменным нового фрейма
void PopParams(Node_t* node, FILE* asm_file, const LocalTable* table) {
    if (!node)
        return;

    if (node->val.type == OP && node->val.op == OP_COMMA) {
        PopParams(node->right_son, asm_file, table);
        PopParams(node->left_son, asm_file, table);

        return;
    }

    ssize_t idx = FindLocalVar(table, node->val.index);
    fprintf(asm_file, "POP [BX + %zd]\n", idx);
}