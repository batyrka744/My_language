#include "Rec_reader.h"



Node_t* GetGrammar(Parser* parser) {
    ASSERT_OK(parser);

    parser->pos = 0;
    Node_t* root = NULL;

    while (CUR_TOK->val.type != OP || CUR_TOK->val.op != OP_END) {
        Node_t* node = GetStatement(parser);
        if (root == NULL)
            root = node;
        else
            root = NewOp(OP_SEMI, root, node);
    }
    EXCEPT_OP(OP_END);
    
    return root;
}

Node_t* GetStatement(Parser* parser) {
    ASSERT_OK(parser);

    if (CUR_TOK->val.type == OP) {
        return GetOp(parser);

    } else if (CUR_TOK->val.type == VAR) {
        Node_t* var = parser->tokens[parser->pos++];

        EXCEPT_OP(OP_ASSIGN);
        Node_t* expr = GetExpression(parser);

        EXCEPT_OP(OP_SEMI);

        return NewOp(OP_ASSIGN, var, expr);
    }

    SYN_ERROR(parser, "You can't write only number without statement");
    return NULL;
}

Node_t* GetOp(Parser* parser) {
    ASSERT_OK(parser);

    op_type op = parser->tokens[parser->pos++]->val.op;
    switch(op) {

        case OP_IF: {
            EXCEPT_OP(OP_LPAREN);
            Node_t* condition = GetExpression(parser);
            EXCEPT_OP(OP_RPAREN);

            Node_t* body = GetBlock(parser);

            if (CUR_TOK->val.type == OP && CUR_TOK->val.op == OP_ELSE) {
                parser->pos++;
                Node_t* body_else = GetBlock(parser);
                Node_t* el = NewOp(OP_ELSE, body, body_else);

                return NewOp(OP_IF, condition, el);
            } 

            return NewOp(OP_IF, condition, body);
        }

        case OP_WHILE: {
            EXCEPT_OP(OP_LPAREN);
            Node_t* condition = GetExpression(parser);
            EXCEPT_OP(OP_RPAREN);

            parser->loop_deepth++;
            Node_t* body = GetBlock(parser);
            parser->loop_deepth--;

            return NewOp(OP_WHILE, condition, body);
        }

        case OP_BREAK: 
            if (parser->loop_deepth == 0) 
                SYN_ERROR(parser, "You can't use 'fisting_ass' outside 'dungeon_master'");

            EXCEPT_OP(OP_SEMI);
            return NewOp(OP_BREAK, NULL, NULL);
           

        case OP_IN: {
            EXCEPT_OP(OP_LPAREN);
            if (CUR_TOK->val.type != VAR) {
                SYN_ERROR(parser, "");
            }
            Node_t* var = parser->tokens[parser->pos++];

            EXCEPT_OP(OP_RPAREN);
            EXCEPT_OP(OP_SEMI);

            return NewOp(OP_IN, var, NULL);
        }

        case OP_OUT: {
            EXCEPT_OP(OP_LPAREN);
            Node_t* expr = GetExpression(parser);

            EXCEPT_OP(OP_RPAREN);
            EXCEPT_OP(OP_SEMI);

            return NewOp(OP_OUT, expr, NULL);
        }

        case OP_DOUBLE: {
            Node_t* var = parser->tokens[parser->pos++];
            EXCEPT_OP(OP_ASSIGN);
            Node_t* expr = GetExpression(parser);

            EXCEPT_OP(OP_SEMI);

            return NewOp(OP_DOUBLE, var, expr);
        }

        case OP_ELSE:
            SYN_ERROR(parser, "You can't use 'fuck_you' without 'boss_of_this_gym' before");
            break;
        
        default:
            if (parser->has_error == false)
                printf(BLUE "Compilier doesn't know '%s' yet\n" RESET, OP_TABLE[find_op_by_type(op)].name);
            return NULL;
    }
    return NULL;
}

Node_t* GetBlock(Parser* parser) {
    ASSERT_OK(parser);

    EXCEPT_OP(OP_LBRACE);
    Node_t* root = NULL;

    while (CUR_TOK->val.type != OP || CUR_TOK->val.op != OP_RBRACE) {
        Node_t* node = GetStatement(parser);
        if (root == NULL) 
            root = node;
        else
            root = NewOp(OP_SEMI, root, node);
    }
    EXCEPT_OP(OP_RBRACE);
    return root;
}

Node_t* GetExpression(Parser* parser) {
    ASSERT_OK(parser);

    Node_t* val = GetTerm(parser);

    while (CUR_TOK->val.type == OP && (CUR_TOK->val.op == ADD || CUR_TOK->val.op == SUB)) {
        op_type op = CUR_TOK->val.op;
        parser->pos++;

        Node_t* val2 = GetTerm(parser);

        if (op == ADD)
            val = _ADD(val, val2);
        else
            val = _SUB(val, val2);
    }
    return val;
}

Node_t* GetTerm(Parser* parser) {
    ASSERT_OK(parser);

    Node_t* val = GetPower(parser);
    while (CUR_TOK->val.type == OP && (CUR_TOK->val.op == MUL || CUR_TOK->val.op == DIV)) {
        op_type op = CUR_TOK->val.op;
        parser->pos++;

        Node_t* val2 = GetPower(parser);
        
        if (op == MUL)
            val = _MUL(val, val2);
        else { 
            if (val2->val.type == NUM && val2->val.num == 0) {
                printf(RED "division by 0\n" RESET);
                return val2;
            }
            val = _DIV(val, val2); 
        }
    }
    return val;
}

Node_t* GetPower(Parser* parser) {
    ASSERT_OK(parser);

    Node_t* val = GetPrimary(parser);
    while (CUR_TOK->val.type == OP && CUR_TOK->val.op == POWER) {
        parser->pos++;

        Node_t* val2 = GetPrimary(parser);
        
        val = NewOp(POWER, val, val2);
    }
    return val;
}

Node_t* GetPrimary(Parser* parser) {
    ASSERT_OK(parser);

    if (CUR_TOK->val.op == OP_LPAREN) {

        parser->pos++;
        Node_t* val = GetExpression(parser);

        EXCEPT_OP(OP_RPAREN);
        return val;
    }

    if (CUR_TOK->val.type == OP && CUR_TOK->val.op == SUB) {
        parser->pos++;
        return _MUL(_NUM(-1), GetPrimary(parser));
    }
    
    if (CUR_TOK->val.type == NUM || CUR_TOK->val.type == VAR) {
        return parser->tokens[parser->pos++];
    }

    if (CUR_TOK->val.type == OP) {
        return GetFunc(parser);
    }
    
    return NULL;
}

Node_t* GetFunc(Parser* parser) {
    ASSERT_OK(parser);

    Node_t* node = parser->tokens[parser->pos++];
    if (CUR_TOK->val.op == OP_LPAREN) {
        parser->pos++;
        Node_t* left = GetExpression(parser);
        node->left_son = left;
        left->parent = node;
    }

    EXCEPT_OP(OP_RPAREN);
    return node;
}

void SyntaxError(Parser* parser, const char* warning, const char* file, int line, const char* func) {
    my_assert(parser,);
    my_assert(file,);
    my_assert(func,);

    parser->has_error = true;

    static const char* phrases[] = {
        "WRONG DOOR! The leather club is two blocks down!",
        "FUCK YOU! Fix your syntax, leather man!",
        "Syntax error! That'll cost you 300 bucks.",
        "You're clearly NOT the boss of tis gym. Check your code.",
        "Oh shit, your code is broken."
    };

    size_t count = sizeof(phrases) / sizeof(phrases[0]);
    

    printf(RED "%s\n" RESET, phrases[rand() % count]);
    printf(MAGENTA "%s\n", warning);
    printf(YELLOW "At token #%zu | %s:%d (%s)\n" RESET, parser->num_tokens, file, line, func);
    parser->pos++;
    //exit(-1);
}
