#include "Rec_reader.h"



void RecReading(Parser* parser) {
    my_assert(parser,);

    parser->pos = 0;
    parser->root = GetGrammar(parser);
}

Node_t* GetGrammar(Parser* parser) {
    my_assert(parser, NULL);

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
    my_assert(parser, NULL);

    if (CUR_TOK->val.type == OP) {
        

    } else if (CUR_TOK->val.type == VAR) {
        Node_t* var = parser->tokens[parser->pos++];

        EXCEPT_OP(OP_ASSIGN);
        Node_t* expr = GetExpression(parser);

        EXCEPT_OP(OP_SEMI);

        return NewOp(OP_ASSIGN, var, expr);
    }

    SyntaxError();
    return NULL;
}

Node_t* GetOp(Parser* parser) {
    my_assert(parser, NULL);

    switch(parser->tokens[parser->pos++]->val.op) {

        case OP_IF: {
            EXCEPT_OP(OP_LPAREN);
            Node_t* condition = GetExpression(parser);
            EXCEPT_OP(OP_RPAREN);

            EXCEPT_OP(OP_LBRACE);
            Node_t* body = GetStatement(parser);
            EXCEPT_OP(OP_RBRACE);

            return NewOp(OP_IF, condition, body);
        }

        case OP_WHILE: {
            EXCEPT_OP(OP_LPAREN);
            Node_t* condition = GetExpression(parser);
            EXCEPT_OP(OP_RPAREN);

            EXCEPT_OP(OP_LBRACE);
            Node_t* body = GetStatement(parser);
            EXCEPT_OP(OP_RBRACE);

            return NewOp(OP_WHILE, condition, body);
        }

        case OP_IN: {
            EXCEPT_OP(OP_LPAREN);
            if (CUR_TOK->val.type != VAR) {
                SyntaxError();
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
        
        default:
            printf(YELLOW "Compilier doesn't know thi syntax yet\n" RESET);
            return NULL;
    }
    return NULL;
}

Node_t* GetExpression(Parser* parser) {
    my_assert(parser, NULL);

    Node_t* val = GetTerm(parser);

    while (CUR_TOK->val.type == OP && (CUR_TOK->val.op == MUL || CUR_TOK->val.op == DIV)) {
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
    my_assert(parser, NULL);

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
    my_assert(parser, NULL);

    Node_t* val = GetPrimary(parser);
    while (CUR_TOK->val.type == OP || CUR_TOK->val.op == POWER) {
        parser->pos++;

        Node_t* val2 = GetPrimary(parser);
        
        val = NewOp(POWER, val, val2);
    }
    return val;
}

Node_t* GetPrimary(Parser* parser) {
    my_assert(parser, NULL);

    if (CUR_TOK->val.op == OP_LPAREN) {

        parser->pos++;
        Node_t* val = GetExpression(parser);

        if (CUR_TOK->val.op != OP_RPAREN || CUR_TOK->val.type == OP)
            SyntaxError();

        parser->pos++;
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
    
    SyntaxError();
    return NULL;
}

Node_t* GetFunc(Parser* parser) {
    my_assert(parser,);

    Node_t* node = parser->tokens[parser->pos++];
    if (CUR_TOK->val.op == OP_LPAREN) {
        parser->pos++;
        Node_t* left = GetExpression(parser);
        node->left_son = left;
        left->parent = node;
    }
    if (CUR_TOK->val.op != OP_RPAREN || CUR_TOK->val.type == OP) {
        SyntaxError();
    }
        
    return node;
}

void SyntaxError() {
    printf(RED "Syntax Error\n" RESET);
    exit(-1);
}

