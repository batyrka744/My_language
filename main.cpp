#include "Frontend/Rec_reader.h"
#include "Frontend/Lexer.h"
#include "Common/Lang_dump.h"
#include "Common/Tree_cmds.h"
#include "Backend/Backend.h"

#include <time.h>

#define ASM_FILE "Virtual_machine//Assembler//back.asm"

int main() {
    srand(time(NULL));
    
    Parser parser = {0};
    init_project(&parser);

    CreateLex(&parser);
    LangDump_file(&parser, ERR_OK, __FILE__, __LINE__, __func__);

    parser.root = GetGrammar(&parser);
    LangDump_file(&parser, ERR_OK, __FILE__, __LINE__, __func__);

    CompileToAsm(&parser, ASM_FILE);

    destroy_project(&parser);
    return 0;
}
