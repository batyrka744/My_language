#pragma once

#include "Tree_cmds.h"

#include <assert.h>

#define LOG_FILE "Dumps/log.html"

#define LIGHT_GREEN_RGB "#90EE90"
#define YELLOW_RGB "#FFA500"
#define LIGHT_BLUE_RGB "#87CEFA"
#define BLUE_RGB "#0000FF"
#define PURPLE_RGB "#BA55D3"
#define GREY_RGB "#D3D3D3"

#define VAR_RGB "#00FFFF"

#define RED_RGB "#B22222"
#define GREEN_RGB "#2E8B57"


#define DOT_FILE "Dumps\\graph_dump.dot"
#define GRAPH_PNG "Dumps\\graph.png"
#define DIRECTORY "Dumps"


#define ASSERT_OK(parser) \
ON_DEBUG(\
    do {\
    errors err = LangVerify(parser);\
    if (err != ERR_OK) {\
        LangDump_file(parser, err, __FILE__, __LINE__, __func__);\
        assert(false);}\
    } while(false)\
)



void LangDump_file(Parser* parser, errors err_code, const char* file, int line, const char* func);

void TreeDumpGraph(Node_t* root, VarTable* vars, const char* reason);

const char* ErrCode(errors err);

void RecOutputFull(Node_t* node, VarTable* vars, FILE* file);

void RecOutputMin(Node_t* node, VarTable* vars, FILE* file);

void DumpTokens(Parser* parser, FILE* log_file);
