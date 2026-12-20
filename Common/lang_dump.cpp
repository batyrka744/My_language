#include "Lang_dump.h"

//#define FULL_DUMP

void LangDump_file(Parser* parser, errors err_code, const char* file, int line, const char* func) {
    FILE* log_file = fopen(LOG_FILE, "w"); 
    my_assert_tell(log_file != NULL, "Open-file err",);

    fprintf(log_file, "<pre>\n");
    fprintf(log_file, "############################## LANG DUMP ##############################\n");
    fprintf(log_file, "Error code: %d (%s)\n", err_code, ErrCode(err_code));
    fprintf(log_file, "Called from: %s() at %s:%d\n\n", func, file, line);

    fprintf(log_file, "$$$$$$$$$$$$$$$$$ DUMP PARSER_ELEMS $$$$$$$$$$$$$$$$$\n");
    fprintf(log_file, "\nPointer to parser: %p, current root: [%p]\n", parser, (void*)parser->root);
    fprintf(log_file, "Buffer: %p, file_size: %zu, has_error: %s, in_func: %s, loop_deepth: %zu, pos: %zu\n\n", 
            parser->buffer, parser->file_size, parser->has_error ? "true" : "false", 
            parser->in_func ? "true" : "false", parser->loop_deepth, parser->pos);

    fprintf(log_file, "========== DUMP VAR_TABLE =========\n");
    fprintf(log_file, "capacity = %d\n", parser->vars.capacity);
    fprintf(log_file, "size = %d\n", parser->vars.size);
    fprintf(log_file, "vars [%p]\n{\n", parser->vars.names);
    for (size_t i = 0; i < parser->vars.size; i++) {
        fprintf(log_file, "\tvar%d: %p - \"%s\"\n", i, parser->vars.names[i], parser->vars.names[i]);
    }         
    fprintf(log_file, "}\n");

    fprintf(log_file, "\npointer to VarTable: %p\npointer to array with var names: %p "
                    "\nVarTable capacity: %zu\nnum_of_vars: %zu\";\n",
            &parser->vars, parser->vars.names, parser->vars.capacity, parser->vars.size);


    DumpTokens(parser, log_file);


    
    fprintf(log_file, "</pre>\n");

    if (parser->root) {
        TreeDumpGraph(parser->root, &parser->vars, "In LangDump_file");
    }
    
    fprintf(log_file, "<img src=\"graph.png\">\n<hr>\n");

    fclose(log_file);
}

void DumpTokens(Parser* parser, FILE* log_file) {
    my_assert(parser,);
    my_assert(log_file,);

    fprintf(log_file, "\n=========== DUMP TOKENS ==========\n");
    fprintf(log_file, "Pointer to tokens: %p, num_tokens: %zu\n", parser->tokens, parser->num_tokens);

    for (size_t i = 0; i < parser->num_tokens; i++) {
        fprintf(log_file, "[%zu] ", i);

        switch(parser->tokens[i]->val.type) {

            case NUM:
                fprintf(log_file, "NUM (\"%lg\") - %p\n", parser->tokens[i]->val.num, parser->tokens[i]);
                break;
            
            case VAR:
                fprintf(log_file, "VAR (%zu: \"%s\") - %p\n", 
                        parser->tokens[i]->val.index, parser->vars.names[parser->tokens[i]->val.index], parser->tokens[i]);
                break;

            case OP:
                fprintf(log_file, "OP (\"%s\") - %p\n", 
                        OP_TABLE[find_op_by_type(parser->tokens[i]->val.op)].name, parser->tokens[i]);
                break;
            
            default:
                fprintf(log_file, "UNKNOWN TYPE OF NODE");
                CHECK_POINT
                break;
        }
    }
}

void TreeDumpGraph(Node_t* root, VarTable* vars, const char* reason) {
    my_assert(root != NULL,);
    my_assert(vars != NULL,);
    my_assert(reason != NULL,);

    FILE* file = fopen(DOT_FILE, "w");
    my_assert(file != NULL,);

    fprintf(file, "digraph Tree {\n");
    fprintf(file, "\trankdir=TB;\n");
    fprintf(file, "\tnode [style=filled, fillcolor=\"" VAR_RGB "\"];\n\n");

    fprintf(file, "\tlabelloc=\"t\";\n");
    fprintf(file, "\tlabeljust=\"l\";\n");
    fprintf(file, "\tlabel=\"Dump: %s \npointer to root: %p | pointer to VarTable: %p | pointer to array with var names: %p "
                    "| VarTable capacity: %zu | num_of_vars: %zu\";\n",
            reason, root, vars, vars->names, vars->capacity, vars->size);
    fprintf(file, "\tfontsize=16;\n\n");
    

    #ifdef FULL_DUMP
        RecOutputFull(root, vars, file);
    #else
        RecOutputMin(root, vars, file);
    #endif
    
    fprintf(file, "}\n");
    fclose(file);

    char command[LEN] = "";
    sprintf(command, "dot -Tpng %s -o %s", DOT_FILE, GRAPH_PNG);
    system(command);
}

const char* ErrCode(errors err) {

    switch(err) {
        case ERR_OK:
            return "ERR_OK";

        case ERR_NULL_PTR:
            return "ERR_NULL_PTR";

        case ERR_NO_MEMORY:
            return "ERR_NO_MEMORY";

        case ERR_TREE_CYCLE:
            return "ERR_TREE_CYCLE";

        case ERR_BAD_VAR_IDX:
            return "ERR_BAD_VAR_IDX";

        case ERR_INVALID_CHILDREN:
            return "ERR_INVALID_CHILDREN";

        case ERR_UNKNOWN_NODE_TYPE:
            return "ERR_UNKNOWN_NODE_TYPE";

        case ERR_NOT_DESTROYED:
            return "ERR_NOT_DESTROYED";

        case ERR_WRONG_CAPACITY:
            return "ERR_WRONG_CAPACITY";

        default:
            return "UNKNOWN ERROR";
    }
    return "SWITCH ERROR ERROR";
}

void RecOutputFull(Node_t* node, VarTable* vars, FILE* file) {
    my_assert(node != NULL,);
    my_assert(vars != NULL,);
    my_assert(file != NULL,);

    switch(node->val.type) {

        case NUM:
            fprintf(file, "\tnode%p [shape=Mrecord, label=\"{ node: %p | parent: %p | NUM | %lg | { <l> L: %p | <r> R: %p } }\"];\n",
                    node, node, node->parent, node->val.num, node->left_son, node->right_son);
            break;

        case VAR:
            fprintf(file, "\tnode%p [shape=Mrecord, fillcolor=\"#FFFF00\", label=\"{ node: %p | parent: %p | VAR [%zd] | %s | { <l> L: %p | <r> R: %p } }\"];\n",
                    node, node, node->parent, node->val.index, vars->names[node->val.index], node->left_son, node->right_son);
            break;

        case OP: {
            char color[256] = "";

            switch(node->val.op) {

                case ADD:
                    strcpy(color, LIGHT_GREEN_RGB);
                    break;

                case SUB:
                    strcpy(color, LIGHT_BLUE_RGB);
                    break;

                case MUL:
                    strcpy(color, YELLOW_RGB);
                    break;

                case DIV:
                    strcpy(color, BLUE_RGB);
                    break;  

                default:
                    strcpy(color, PURPLE_RGB);
                    break;
            }
            fprintf(file, "\tnode%p [shape=Mrecord, fillcolor=\"%s\", label=\"{ node: %p | parent: %p | OP [%d] | %s | { <l> L: %p | <r> R: %p } }\"];\n",
                    node, color, node, node->parent, node->val.op, OP_TABLE[find_op_by_type((node->val.op))].name, node->left_son, node->right_son);
            break;
        }

        default:
            fprintf(file, "\tnode%p [shape=Mrecord, fillcolor=\"" GREY_RGB "\", label=\"{ node: %p | parent: %p | UNKNOWN [%d] | num: %lg | idx: %zd | op: %d | { <l> L: %p | <r> R: %p } }\"];\n",
                    node, node, node->parent, node->val.type, node->val.num, node->val.index, node->val.op, node->left_son, node->right_son);
            break;
    }

    if (node->left_son != NULL) {
        fprintf(file, "\tnode%p:l -> node%p [color=\"" RED_RGB "\"];\n", node, node->left_son);

        RecOutputFull(node->left_son, vars, file);
    }     
    if (node->right_son != NULL) {
        fprintf(file, "\tnode%p:r -> node%p [color=\"" GREEN_RGB "\"];\n", node, node->right_son);

        RecOutputFull(node->right_son, vars, file);
    }
}

void RecOutputMin(Node_t* node, VarTable* vars, FILE* file) {
    my_assert(node != NULL,);
    my_assert(vars != NULL,);
    my_assert(file != NULL,);
    
    switch(node->val.type) {

        case NUM:
            fprintf(file, "\tnode%p [shape=circle, label=\" %lg\"];\n", node, node->val.num);
            break;

        case VAR:
            fprintf(file, "\tnode%p [shape=square, fillcolor = \"#FFFF00\", label=\" %s\"];\n", node, vars->names[node->val.index]);
            break;

        case OP: {
            char color[256] = "";
            switch(node->val.op) {

                case ADD:
                    strcpy(color, LIGHT_GREEN_RGB);
                    break;

                case SUB:
                    strcpy(color, LIGHT_BLUE_RGB);
                    break;

                case MUL:
                    strcpy(color, YELLOW_RGB);
                    break;

                case DIV:
                    strcpy(color, BLUE_RGB);
                    break;  
                    
                default:
                    strcpy(color, PURPLE_RGB);
                    break;
            }
            fprintf(file, "\tnode%p [shape=invtriangle, fillcolor=\"%s\", label=\" %s\"];\n", node, color, OP_TABLE[find_op_by_type((node->val.op))].name);
            break;
        }
        default:
            fprintf(file, "\tnode%p [fillcolor=\"" GREY_RGB "\", label=\"unknown value_type: %d\"];\n", node, node->val.type);
            break;
    }

    if (node->left_son != NULL) {
        fprintf(file, "\tnode%p -> node%p [color=\"" RED_RGB "\"];\n", node, node->left_son);
        RecOutputMin(node->left_son, vars, file);
    }     
    if (node->right_son != NULL) {
        fprintf(file, "\tnode%p -> node%p [color=\"" GREEN_RGB "\"];\n", node, node->right_son);
        RecOutputMin(node->right_son, vars, file);
    }
}
