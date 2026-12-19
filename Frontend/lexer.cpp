#include "Lexer.h"



void CreateLex(Parser* parser) {
    ASSERT_OK(parser);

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
    parser->tokens[parser->num_tokens++] = NewOp(OP_END, NULL, NULL);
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

void PushToken(Parser* parser, Node_t* node) {
    ASSERT_OK(parser);
    my_assert(node,);

    parser->tokens[parser->num_tokens++] = node;
}
