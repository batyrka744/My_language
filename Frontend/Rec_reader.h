#include "../Common/Tree_cmds.h"

#define CUR_TOK parser->tokens[parser->pos]
#define ERROR printf(RED "Syntax error in %s:%d: \n" RESET, __FILE__, __LINE__);

#define EXCEPT_OP(oper) if (CUR_TOK->val.type != OP || CUR_TOK->val.op != oper) { SyntaxError(); } parser->pos++;


void RecReading(Parser* parser);

Node_t* GetGrammar(Parser* parser);

Node_t* GetExpression(Parser* parser);

Node_t* GetTerm(Parser* parser);

Node_t* GetPower(Parser* parser);

Node_t* GetPrimary(Parser* parser);

void SyntaxError();

Node_t* GetOp(Parser* parser);

Node_t* GetStatement(Parser* parser);
