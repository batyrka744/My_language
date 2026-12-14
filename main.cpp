#include "Frontend/Rec_reader.h"
#include "Frontend/Lexer.h"
#include "Common/Lang_dump.h"
#include "Common/Tree_cmds.h"


int main() {
    
    Parser parser = {0};
    init_project(&parser);

    CreateLex(&parser);

    FILE* log_file = fopen(LOG_FILE, "w");
    my_assert(log_file, -1);

    DumpTokens(&parser, log_file);

    DestroyTokens(&parser);
    destroy_project(&parser);

    fclose(log_file);
    return 0;
}
