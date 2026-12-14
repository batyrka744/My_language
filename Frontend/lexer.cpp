#include "Lexer.h"

int main() {
    
    Parser parser = {0};
    init_project(&parser);

    CreateLex(&parser);

    FILE* log_file = fopen(LOG_FILE, "w");
    my_assert(log_file, -1);

    DumpTokens(&parser, log_file);

    DestroyTokens(&parser);
    destroy_project(&parser);

    fclose(log_file);
    return 0;
}

size_t FindVar(VarTable* vars,  const char* name) {
    my_assert(vars, 404);
    my_assert(name, 404);

    for (size_t i = 0; i < vars->size; i++) {
        if (strcmp(vars->names[i], name) == 0) 
            return i;
    }
    ssize_t index = 0;
    AddVar(vars, name, &index);

    return index;
}


void CreateLex(Parser* parser) {
    my_assert(parser,);

    while (parser->buffer[parser->pos] != '\0') {

        if (isspace(parser->buffer[parser->pos])) {
            parser->pos++;
            continue;
        }
        
        switch(parser->buffer[parser->pos]) {

            case '0': case '1': case '2': case '3': case '4': 
            case '5': case '6': case '7': case '8': case '9': {
        
                ParseDigit(parser);
                break;
            }

            default: {
                ParseChars(parser);
                break;
            }
        }
    }
    parser->tokens[parser->num_tokens++] = NewOp(OP_END, NULL, NULL);
}

void ParseDigit(Parser* parser) {
    my_assert(parser,);

    char* end_ptr = NULL;
    var_t val = strtod(parser->buffer + parser->pos, &end_ptr);
    parser->pos = (size_t)(end_ptr - parser->buffer);

    PushToken(parser, _NUM(val));
}

void ParseChars(Parser* parser) {
    my_assert(parser,);

    if (isalpha(parser->buffer[parser->pos]) || parser->buffer[parser->pos] == '_') {

        size_t start = parser->pos;

        
        while (isalnum(parser->buffer[parser->pos]) || parser->buffer[parser->pos] == '_') 
            parser->pos++;
        
        char word[LEN] = "";
        strncpy(word, parser->buffer + start, parser->pos - start);
        ssize_t idx = find_op_by_name((const char*)word);

        if (idx == -1) 
            PushToken(parser, _VAR(word, &parser->vars));
        else 
            PushToken(parser, NewOp(OP_TABLE[idx].type, NULL, NULL));
    }

    else {
        char cmd[2] = {parser->buffer[parser->pos], '\0'};
        ssize_t idx = find_op_by_name(cmd);
        parser->pos++;
    
        if (idx >= 0) 
            PushToken(parser, NewOp(OP_TABLE[idx].type, NULL, NULL));
        else {
            printf(RED "UNKNOWN WORD, char: %c\n" RESET, parser->buffer[parser->pos - 1]);
            CHECK_POINT
        }
            
    }
}

void PushToken(Parser* parser, Node_t* node) {
    my_assert(parser,);
    my_assert(node,);

    parser->tokens[parser->num_tokens++] = node;
}

void DestroyTokens(Parser* parser) {
    my_assert(parser,);

    free(parser->tokens);
    parser->tokens = 0;
    parser->num_tokens = 0;
}

void DumpTokens(Parser* parser, FILE* log_file) {
    my_assert(parser,);
    my_assert(log_file,);

    fprintf(log_file, "Poшnter to tokens: %p, num_tokens: %zu\n", parser->tokens, parser->num_tokens);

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