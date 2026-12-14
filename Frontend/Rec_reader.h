#include "../Common/Tree_cmds.h"

#define ERROR printf(RED "Syntax error in %s:%d: \n" RESET, __FILE__, __LINE__);



void RecReading(Parser* project);

Node_t* GetGrammar(Parser* project);

Node_t* GetExpression(Parser* project);

Node_t* GetTerm(Parser* project);

Node_t* GetPower(Parser* project);

Node_t* GetPrimary(Parser* project);

Node_t* GetNumber(Parser* project);

Node_t* GetVarOrFunc(Parser* project);

void ReadWord(Parser* project, char* str);

void SyntaxError();

