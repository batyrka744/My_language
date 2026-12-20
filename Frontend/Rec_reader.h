#include "../Common/Tree_cmds.h"
#include "../Common/Lang_dump.h"

#define CUR_TOK parser->tokens[parser->pos]


#define SYN_ERROR(parser, warning) SyntaxError(parser, warning, __FILE__, __LINE__, __func__)

//проверяет соответствие следующего элемента массива и двигает указатель
#define EXCEPT_OP(oper) if (CUR_TOK->val.type != OP || CUR_TOK->val.op != oper) {   \
        char warning[LEN] = "";                                                      \
        char real[LEN] = "";                                                          \
        ssize_t idx_exp = find_op_by_type(oper);                                       \
        my_assert(idx_exp != -1, NULL);                                                 \
                                                                                         \
        if (CUR_TOK->val.type == OP) {                                                    \
            ssize_t idx_real = find_op_by_type(CUR_TOK->val.op);                           \
            my_assert(idx_real != -1, NULL);                                                \
                                                                                             \
            strcpy(real, OP_TABLE[idx_real].name);                                            \
                                                                                               \
        } else if (CUR_TOK->val.type == VAR) {                                                  \
            strcpy(real, parser->vars.names[CUR_TOK->val.index]);                                \
                                                                                                  \
        } else {                                                                                   \
            sprintf(real, "%lg", CUR_TOK->val.num);                                                 \
                                                                                                     \
        } sprintf(warning, "Hey buddy, I think you got the wrong token. Expected '%s', not '%s'",     \
                OP_TABLE[idx_exp].name, real);                                                         \
        SYN_ERROR(parser, warning);                                                                     \
    } else parser->pos++;


Node_t* GetGrammar(Parser* parser);

Node_t* GetStatement(Parser* parser);

Node_t* GetCall(Parser* parser);

Node_t* GetOp(Parser* parser);

Node_t* GetRet(Parser* parser);

Node_t* GetFunction(Parser* parser);

Node_t* GetIf(Parser* parser);

Node_t* GetWhile(Parser* parser);

Node_t* GetIn(Parser* parser);

Node_t* GetOut(Parser* parser);

Node_t* GetBreak(Parser* parser);

Node_t* GetBlock(Parser* parser);

Node_t* GetCompare(Parser* parser);

Node_t* GetExpression(Parser* parser);

Node_t* GetTerm(Parser* parser);

Node_t* GetPower(Parser* parser);

Node_t* GetPrimary(Parser* parser);

Node_t* GetFunc(Parser* parser);

void SyntaxError(Parser* parser, const char* warning, const char* file, int line, const char* func);
