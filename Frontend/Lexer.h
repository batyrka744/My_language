#pragma once

#include "../Common/Tree_cmds.h"
#include "../Common/Lang_dump.h"

#include <ctype.h>


void PushToken(Parser* parser, Node_t* node);

void DumpTokens(Parser* parser, FILE* log_file);

void CreateLex(Parser* parser);

void ParseChars(Parser* parser);

void ParseDigit(Parser* parser);

void ParseComment(Parser* parser);
