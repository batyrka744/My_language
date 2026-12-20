#include "Rec_reader.h"


//парсит грамматику методом РБНФ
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
    
    return Simplify(root);
}

//парсит оператор
Node_t* GetStatement(Parser* parser) {
    ASSERT_OK(parser);

    if (CUR_TOK->val.type == OP) {
        return GetOp(parser);

    } else if (CUR_TOK->val.type == VAR) {

        if (parser->tokens[parser->pos + 1]->val.type == OP && parser->tokens[parser->pos + 1]->val.op == OP_LPAREN) {
            Node_t* call = GetCall(parser);
            EXCEPT_OP(OP_SEMI);
            return call;
        }
        Node_t* var = parser->tokens[parser->pos++];

        EXCEPT_OP(OP_ASSIGN);
        Node_t* expr = GetCompare(parser);

        EXCEPT_OP(OP_SEMI);

        return NewOp(OP_ASSIGN, var, expr);
    }

    SYN_ERROR(parser, "You can't write only number without statement");
    return NULL;
}

//парсит вызов функции
Node_t* GetCall(Parser* parser) {
    ASSERT_OK(parser);

    Node_t* func_name = parser->tokens[parser->pos++];
    EXCEPT_OP(OP_LPAREN);
    Node_t* args = NULL;

    if (CUR_TOK->val.type != OP || CUR_TOK->val.op != OP_RPAREN) {
       args = GetCompare(parser);

       while (CUR_TOK->val.type == OP && CUR_TOK->val.op == OP_COMMA) {
            parser->pos++;
            args = NewOp(OP_COMMA, args, GetCompare(parser));
       }
    }
    EXCEPT_OP(OP_RPAREN);
    return NewOp(OP_CALL, func_name, args);
}

//парсит операцию
Node_t* GetOp(Parser* parser) {
    ASSERT_OK(parser);

    op_type op = parser->tokens[parser->pos++]->val.op;

    switch(op) {

        case OP_IF: 
            return GetIf(parser);

        case OP_WHILE: 
            return GetWhile(parser);

        case OP_IN: 
            return GetIn(parser);
            
        case OP_OUT: 
            return GetOut(parser);

        case OP_FUNC: 
            return GetFunction(parser);
            
        case OP_RET:
            return GetRet(parser);

        case OP_BREAK: 
            return GetBreak(parser);

        case OP_ELSE:
            SYN_ERROR(parser, "You can't use 'fuck_you' without 'boss_of_this_gym' before");
            break;

        default:
            if (parser->has_error == false)
                printf(BLUE "You can't use '%s' here\n" RESET, OP_TABLE[find_op_by_type(op)].name);
            break;
    }
    return NULL;
}

//парсит break
Node_t* GetBreak(Parser* parser) {
    ASSERT_OK(parser);

    if (parser->loop_deepth == 0) 
        SYN_ERROR(parser, "You can't use 'fisting_ass' outside 'dungeon_master'");

    EXCEPT_OP(OP_SEMI);
    return NewOp(OP_BREAK, NULL, NULL);
}

//парсит return
Node_t* GetRet(Parser* parser) {
    ASSERT_OK(parser);

    if (parser->in_func == false) 
        SYN_ERROR(parser, "You can't use 'cum' outside function");

    Node_t* expr = NULL;
    if (CUR_TOK->val.type != OP || CUR_TOK->val.op != OP_SEMI) {
        expr = GetCompare(parser);
    }

    EXCEPT_OP(OP_SEMI);
    return NewOp(OP_RET, expr, NULL);
}

//парсит объявление функции
Node_t* GetFunction(Parser* parser) {
    ASSERT_OK(parser);

    if (CUR_TOK->val.type != VAR)
        SYN_ERROR(parser, "Wrong function's name");
    
    if (parser->in_func == true)
        SYN_ERROR(parser, "You can't describe function inside other one");

    parser->in_func = true;
    Node_t* func_name = parser->tokens[parser->pos++];

    EXCEPT_OP(OP_LPAREN);
    Node_t* args = NULL;

    if (CUR_TOK->val.type != OP || CUR_TOK->val.op != OP_RPAREN) {

        if (CUR_TOK->val.type != VAR) 
            SYN_ERROR(parser, "You can use only vars in function's description");

        args = parser->tokens[parser->pos++];

        while (CUR_TOK->val.type == OP && CUR_TOK->val.op == OP_COMMA) {    //если несколько аргументов
            parser->pos++;

            if (CUR_TOK->val.type != VAR) 
                SYN_ERROR(parser, "You can use only vars in function's description");

            args = NewOp(OP_COMMA, args, parser->tokens[parser->pos++]);
        }
    }
    EXCEPT_OP(OP_RPAREN);
    func_name->left_son = args;

    if (args)
        args->parent = func_name;

    Node_t* body = GetBlock(parser);
    parser->in_func = false;

    return NewOp(OP_FUNC, func_name, body);
}

//парсит вывод
Node_t* GetOut(Parser* parser) {
    ASSERT_OK(parser);

    EXCEPT_OP(OP_LPAREN);
    Node_t* expr = GetCompare(parser);

    EXCEPT_OP(OP_RPAREN);
    EXCEPT_OP(OP_SEMI);

    return NewOp(OP_OUT, expr, NULL);
}

//парсит ввод
Node_t* GetIn(Parser* parser) {
    ASSERT_OK(parser);

    EXCEPT_OP(OP_LPAREN);
    if (CUR_TOK->val.type != VAR) 
        SYN_ERROR(parser, "");
    
    Node_t* var = parser->tokens[parser->pos++];

    EXCEPT_OP(OP_RPAREN);
    EXCEPT_OP(OP_SEMI);

    return NewOp(OP_IN, var, NULL);
}

//парсит цикл
Node_t* GetWhile(Parser* parser) {
    ASSERT_OK(parser);

    EXCEPT_OP(OP_LPAREN);
    Node_t* condition = GetCompare(parser);
    EXCEPT_OP(OP_RPAREN);

    parser->loop_deepth++;
    Node_t* body = GetBlock(parser);
    parser->loop_deepth--;

    return NewOp(OP_WHILE, condition, body);
}

//парсит условный оператор
Node_t* GetIf(Parser* parser) {
    ASSERT_OK(parser);

    EXCEPT_OP(OP_LPAREN);
    Node_t* condition = GetCompare(parser);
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





//парсит блок операторов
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

//парсит сравнение
Node_t* GetCompare(Parser* parser) {
    ASSERT_OK(parser);

    Node_t* val = GetExpression(parser);
    op_type comp_op = CUR_TOK->val.op;
    node_type comp_type = CUR_TOK->val.type;

    if (comp_type == OP) {

        switch(comp_op) {

            case OP_JA:
            case OP_JB:
            case OP_JAE:
            case OP_JBE:
            case OP_JE:
            case OP_JNE: {
                parser->pos++;
                Node_t* val2 = GetExpression(parser);
                val = NewOp(comp_op, val, val2);
                break;
            }

            default:
                break;
        }
    }
    return val;
}

//парсит + и -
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

//парсит * и -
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

//парсит степень (за неимением команды степени в ассемблере не используется)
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

//парсит скобки
Node_t* GetPrimary(Parser* parser) {
    ASSERT_OK(parser);

    if (CUR_TOK->val.type == VAR) {
        if (parser->tokens[parser->pos + 1]->val.type == OP && parser->tokens[parser->pos + 1]->val.op == OP_LPAREN) 
            return GetCall(parser);
        
        return parser->tokens[parser->pos++];
    }
    if (CUR_TOK->val.type == OP && CUR_TOK->val.op == OP_LPAREN) {

        parser->pos++;
        Node_t* val = GetCompare(parser);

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

//парсит стандартные функции
Node_t* GetFunc(Parser* parser) {
    ASSERT_OK(parser);

    Node_t* node = parser->tokens[parser->pos++];
    if (CUR_TOK->val.op == OP_LPAREN) {

        parser->pos++;
        Node_t* left = GetCompare(parser);
        node->left_son = left;
        left->parent = node;
    }

    EXCEPT_OP(OP_RPAREN);
    return node;
}

//синтаксическая ошибка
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
    printf(YELLOW "At token #%zu | %s:%d (%s)\n" RESET, parser->pos, file, line, func);
    parser->pos++;
}
