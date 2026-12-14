#pragma once

#include "../Common/Tree_cmds.h"


#define LOG_FILE "log.txt"
#define MAX_CHARS 100000

void PushToken(Parser* parser, Node_t* node);

void DestroyTokens(Parser* parser);

void DumpTokens(Parser* parser, FILE* log_file);

void CreateLex(Parser* parser);

void ParseChars(Parser* parser);

void ParseDigit(Parser* parser);
