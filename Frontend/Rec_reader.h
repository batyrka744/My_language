#include "../Common/Tree_cmds.h"

#define CUR_TOK parser->tokens[parser->pos]
#define ERROR printf(RED "Syntax error in %s:%d: \n" RESET, __FILE__, __LINE__);



void RecReading(Parser* parser);

Node_t* GetGrammar(Parser* parser);

Node_t* GetExpression(Parser* parser);

Node_t* GetTerm(Parser* parser);

Node_t* GetPower(Parser* parser);

Node_t* GetPrimary(Parser* parser);

Node_t* GetNumber(Parser* parser);

Node_t* GetVarOrFunc(Parser* parser);

void ReadWord(Parser* parser, char* str);

void SyntaxError();

