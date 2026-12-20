#include "Lexer.h"



void CreateLex(Parser* parser) {
    ASSERT_OK(parser);

    LexBuffer(parser, parser->buffer, parser->file_size);
    PushToken(parser, NewOp(OP_END, NULL, NULL));
}

void LexBuffer(Parser* parser, char* buf, size_t size) {
    ASSERT_OK(parser);

    char* old_buf = parser->buffer;
    size_t old_size = parser->file_size;
    size_t old_pos = parser->pos;

    parser->buffer = buf;
    parser->file_size = size;
    parser->pos = 0;

    while (parser->buffer[parser->pos] != '\0') {

        if (isspace(parser->buffer[parser->pos])) {
            parser->pos++;
            continue;
        }
        
        switch(parser->buffer[parser->pos]) {

            case '0': case '1': case '2': case '3': case '4': 
            case '5': case '6': case '7': case '8': case '9': 
        
                ParseDigit(parser);
                break;

            case '#':
                ParseComment(parser);
                break;

            default: 
                ParseChars(parser);
                break;
        }
    }

    parser->buffer = old_buf;
    parser->file_size = old_size;
    parser->pos = old_pos;
}

void ParseInclude(Parser* parser) {
    ASSERT_OK(parser);

    while(isspace(parser->buffer[parser->pos]))
        parser->pos++;

    if (parser->buffer[parser->pos] == '"') {
        char name[LEN] = "";
        parser->pos++;

        size_t i = 0;
        while (parser->buffer[parser->pos] != '"' && parser->buffer[parser->pos] != '\0') {
            name[i++] = parser->buffer[parser->pos++];
        }
        name[i] = '\0';

        if(parser->buffer[parser->pos] == '"')
            parser->pos++;

        size_t inc_size = 0;
        char* inc_buf = ReadFromFile(name, &inc_size);

        my_assert(inc_buf,);
        LexBuffer(parser, inc_buf, inc_size);
        free(inc_buf);
    }
}

void ParseComment(Parser* parser) {
    ASSERT_OK(parser);
    while (parser->buffer[++parser->pos] != '\n' && parser->pos < parser->file_size);
}

void ParseDigit(Parser* parser) {
    ASSERT_OK(parser);

    char* end_ptr = NULL;
    var_t val = strtod(parser->buffer + parser->pos, &end_ptr);
    parser->pos = (size_t)(end_ptr - parser->buffer);

    PushToken(parser, _NUM(val));
}

void ParseChars(Parser* parser) {
    ASSERT_OK(parser);

    if (isalpha(parser->buffer[parser->pos]) || parser->buffer[parser->pos] == '_') {

        size_t start = parser->pos;

        
        while (isalnum(parser->buffer[parser->pos]) || parser->buffer[parser->pos] == '_') 
            parser->pos++;
        
        char word[LEN] = "";

        strncpy(word, parser->buffer + start, parser->pos - start);
        ssize_t idx = find_op_by_name((const char*)word);


        if (idx == -1) 
            PushToken(parser, _VAR(word, &parser->vars));   

        else if (OP_TABLE[idx].type == OP_300) 
            PushToken(parser, _NUM(300));

        else if (OP_TABLE[idx].type == OP_INCLUDE)
            ParseInclude(parser);

        else 
            PushToken(parser, NewOp(OP_TABLE[idx].type, NULL, NULL));
    }

    else {
        char cmd[3] = {parser->buffer[parser->pos], '\0'};
        if (parser->buffer[parser->pos + 1] == '=') {
            cmd[1] = parser->buffer[parser->pos + 1];
            cmd[2] = '\0';
            parser->pos++;
        }
    
        ssize_t idx = find_op_by_name(cmd);
    
        if (idx >= 0) 
            PushToken(parser, NewOp(OP_TABLE[idx].type, NULL, NULL));
        else {
            printf(RED "UNKNOWN WORD, char: %c\n" RESET, parser->buffer[parser->pos]);
            CHECK_POINT
        }
        parser->pos++;
    }
}

//добавляет токен в массив
void PushToken(Parser* parser, Node_t* node) {
    ASSERT_OK(parser);
    my_assert(node,);

    if (parser->num_tokens >= parser->tok_capacity - 1) {
        Node_t** mem = (Node_t**)realloc(parser->tokens, (parser->tok_capacity * 2 + 1) * sizeof(Node_t*));
        
        my_assert(mem,);
        parser->tokens = mem;
        parser->tok_capacity = parser->tok_capacity * 2 + 1;
    }
    parser->tokens[parser->num_tokens++] = node;
}
