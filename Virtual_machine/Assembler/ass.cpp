#include "assem.h"


int main(int argc, char* argv[]) {
    my_assert(argv != NULL, -1);

    project ass_main = {0};
    AsmState state = {0};        //bytecode, ip, capacity, pass, labels, need second pass  
    
    if (argc == 1)
        start_work(&ass_main, &state, before_ass);  //initialization of structs
    else {
        CHECK_POINT
        char beginning[FILE_NAME_LENGTH] = "";

        strcat(beginning, argv[1]);
        start_work(&ass_main, &state, beginning);  //initialization of structs
    }
        
    
    Assembler(&ass_main, &state);

    if (state.need_second_pass == YES) {
        state.pass = SECOND_PASS;
        Assembler(&ass_main, &state);
    }
    
    fwrite(state.bytecode, sizeof(StackElem_t), state.ip, ass_main.file_write); 
    

    finish_work(&state, &ass_main);
    return 0;
}

/**
 * @brief performs one pass of the assembler
 * 
 * @param[in, out] ass_main structure with data of project
 * @param[in, out] state structure with assembler's haracteristic
 */
void Assembler(project* ass_main, AsmState* state) {
    my_assert(state != NULL,);
    my_assert(ass_main != NULL,)
    my_assert(ass_main->file_write != NULL,);
    my_assert(ass_main->buffer != NULL,);
    
    state->ip = 0;
        
    for (size_t i = 0; i < ass_main->nLines; i++) {
        int res = ParseLine(ass_main->index[i].str, state);
        my_assert(res == 0,);
    }
}

/**
 * @brief parses one string
 * 
 * @param[in] line string that need to parse
 * @param[in, out] state structure with assembler's haracteristic
 * @return int 0 if ok else -1
 */
int ParseLine(const char* line, AsmState* state) {
    my_assert(line != NULL, ERROR);
    my_assert(state != NULL, ERROR);

    int offset = 0;    //num of readed chars
    char first_word[COMMAND_LENGTH] = {0};
    int readed = sscanf(line, "%s%n", first_word, &offset);   //num of readed elems

    if (first_word[0] == ';') 
        return OK;
    
    if (readed != 1)     //если не считалось
        return OK;


    char* colon = strchr(first_word, ':');      //pointer to char with ':'
    
    if (colon != NULL) {
        if (state->pass == FIRST_PASS) {
            *colon = '\0';
            add_label(&state->Case, first_word, state->ip);
        }
        return OK;
    }

    CommandInfo* cmd = FindCommand(first_word);    //name, opcode, arg
    my_assert(cmd != NULL, -1);

    int err = OK;

    if (cmd->arg == ARG_NO) {
        err = ParseNoArg(cmd, line + offset, state);
    }
        
    else {
        err = ParseWithArg(cmd, line + offset, state);
    }
        
    
    return err;
}

/**
 * @brief parses line with no args
 * 
 * @param[in, out] cmd pointer on structure with info about command
 * @param[in] end_of_line pointer to the last readed character
 * @param[in, out] state structure with assembler's haracteristic
 * @return int 0 if ok else -1
 */
int ParseNoArg(const CommandInfo* cmd, const char* end_of_line, AsmState* state) {
    my_assert(cmd != NULL, ERROR);
    my_assert(state != NULL, ERROR);
    my_assert(end_of_line != NULL, ERROR);

    if (CheckRubbish(end_of_line) != 0) {
        printf(RED "Wrong ass-code: command %s expects no arguments, got '%s'\n" RESET, cmd->name, end_of_line);
        return ERROR;
    } 

    state->bytecode[state->ip++] = (StackElem_t)cmd->opcode;   //записываем код команды в буфер

    return OK;
}

/**
 * @brief parses line with arg
 * 
 * @param[in, out] cmd pointer on structure with info about command
 * @param[in] end_of_line pointer to the last readed character
 * @param[in, out] state structure with assembler's haracteristic
 * @return int 0 if ok else -1
 */
int ParseWithArg(const CommandInfo* cmd, const char* end_of_line, AsmState* state) {
    my_assert(cmd != NULL, ERROR);
    my_assert(state != NULL, ERROR);
    my_assert(end_of_line != NULL, ERROR);

    if (cmd->arg == LABEL) {
        char label_name[COMMAND_LENGTH] = {0};
        int offset = 0;

        if (sscanf(end_of_line, "%s%n", label_name, &offset) != 1) {
            printf(RED "Syntax error: rubbish after label '%s'\n" RESET, label_name);
            return ERROR;
        } 
        
        if (CheckRubbish(end_of_line + offset) != 0) {
            printf(RED "Syntax Error: rubbish after label '%s'\n" RESET, label_name);
            return ERROR;
        }

        int target_address = find_label(&state->Case, label_name);   //ищем адрес в таблице меток

        if (target_address == -1) {    //метка ещё не найдена
            state->need_second_pass = YES;
            target_address = 0;
        }
        state->bytecode[state->ip] = (StackElem_t)cmd->opcode;
        state->bytecode[state->ip + 1] = (StackElem_t)target_address;
        state->ip += 2;

        return OK;
    }

    if (cmd->arg == ARG_VALUE) {     //если либо регистр либо число(PUSH) либо оперативная память

        StackElem_t num_val = 0;
        char reg_name[COMMAND_LENGTH] = {0};

        int offset = 0;
        if (sscanf(end_of_line, " [ %lg ]%n", &num_val, &offset) == 1) {

            if(CheckRubbish(end_of_line + offset) != 0) {
                printf(RED "Syntax error: rubbish after number '%lg'\n" RESET, num_val);
                return ERROR;
            }

            if (cmd->opcode == PUSH)
                state->bytecode[state->ip] = (StackElem_t)PUSHm;
            else
                state->bytecode[state->ip] = (StackElem_t)POPm;

            state->bytecode[state->ip + 1] = (StackElem_t)num_val;
            state->ip += 2;

            return OK;
        }

        int val_offset = 0;
        offset = 0;
        if (sscanf(end_of_line, " [ %[^]+ \t\r\n] + %d ]%n", reg_name, &val_offset, &offset) == 2 && offset > 0) {

            int reg_num = FindRegister((const char*)reg_name);   //находим номер регистра в массиве

            if (reg_num == NOT_FOUNDED) {
                printf(RED "Invalid name of register\n" RESET);
                return ERROR;
            }
            if (cmd->opcode == PUSH)
                state->bytecode[state->ip] = (StackElem_t)PUSHmr;
            else
                state->bytecode[state->ip] = (StackElem_t)POPmr;

            state->bytecode[state->ip + 1] = (StackElem_t)reg_num;
            state->bytecode[state->ip + 2]= (StackElem_t)val_offset;
            state->ip += 3;

            return OK;
        }

        if (sscanf(end_of_line, " [ %[^] \t\r\n] ]%n", reg_name, &offset) == 1) {

            if (CheckRubbish(end_of_line + offset) != 0) {
                printf(RED "Syntax error: rubbish after register '%s'\n" RESET, reg_name);
                return ERROR;
            }
            int reg_num = FindRegister((const char*)reg_name);   //находим номер регистра в массиве

            if (reg_num == NOT_FOUNDED) {
                printf(RED "Invalid name of register\n" RESET);
                return ERROR;
            }

            if (cmd->opcode == PUSH)
                state->bytecode[state->ip] = (StackElem_t)PUSHmr;
            else
                state->bytecode[state->ip] = (StackElem_t)POPmr;

            state->bytecode[state->ip + 1] = (StackElem_t)reg_num;
            state->bytecode[state->ip + 2] = 0;
            state->ip += 3;

            return OK;
        }


        if (sscanf(end_of_line, "%lg%n", &num_val, &offset) == 1) {

            if(CheckRubbish(end_of_line + offset) != 0) {
                printf(RED "Syntax error: rubbish after number '%lg'\n" RESET, num_val);
                return ERROR;
            }
            state->bytecode[state->ip] = (StackElem_t)cmd->opcode;
            state->bytecode[state->ip + 1] = (StackElem_t)num_val;
            state->ip += 2;

            return OK;
        }

        if (sscanf(end_of_line, "%s%n", reg_name, &offset) == 1) {

            if (CheckRubbish(end_of_line + offset) != 0) {
                printf(RED "Syntax error: rubbish after register '%s'\n" RESET, reg_name);
                return ERROR;
            }

            int reg_num = FindRegister((const char*)reg_name);   //находим номер регистра в массиве
            if (reg_num == NOT_FOUNDED) {
                printf(RED "Invalid name of register\n" RESET);
                return ERROR;
            }
            if (cmd->opcode == PUSH)
                state->bytecode[state->ip] = (StackElem_t)PUSHr;
            else
                state->bytecode[state->ip] = (StackElem_t)POP;
            state->bytecode[state->ip + 1] = (StackElem_t)reg_num;
            state->ip += 2;

            return OK;
            
        } 
    }   
    return ERROR;
}

/**
 * @brief checks if there is rubbish after command
 * 
 * @param[in] str 
 * @return int 0 if okcelse -1
 */
int CheckRubbish(const char* str) {
    if (str == NULL) 
        return OK;
    

    for (size_t i = 0; str[i] != '\0'; i++) {   //комментарий
        if (str[i] == ';')
            return OK;
        
        if(!isspace((char)str[i])) 
            return ERROR;
        
    }
    return OK;
}

/**
 * @brief finds register in array and returns its num
 * 
 * @param[in] reg_name name of register
 * @return int register's num
 */
static int FindRegister(const char* reg_name) {
    if (reg_name == NULL)
        return NOT_FOUNDED;

    for (size_t i = 0; i < NUM_REGIST; i++) {
        if (registers[i].name == NULL)
            continue;

        if (strcmp(reg_name, registers[i].name) == 0)
            return registers[i].num;
        
    }
    return NOT_FOUNDED;
}




/**
 * @brief splits buffer to strings and puts pointers to them in array
 * 
 * @param[in] buffer array with text
 * @param[in] file_size size of file with text
 * @param[in, out] nLines number of the strings
 * @return Line* array with pointers to the strings and their length(needs to free)
 */
Line* SplitLines(char* buffer, size_t file_size, size_t* nLines) {
    my_assert(file_size != 0, NULL);
    my_assert(buffer != NULL, NULL); 

    Line* index = (Line*)calloc(file_size, sizeof(Line));//ass
    
    size_t str_num = 1;
    index[0].str = &buffer[0];

    for (size_t i = 0; i < file_size; i++) { 

        if (buffer[i] == '\n'  && i < file_size - 1) {
            buffer[i] = '\0';

            index[str_num - 1].len = (size_t)(&buffer[i] - index[str_num - 1].str);
            index[str_num++].str = &buffer[i + 1];
        }
    }
    index[str_num - 1].len = (size_t)(&buffer[file_size] - index[str_num - 1].str);

    *nLines = str_num;

    return index;
}

/**
 * @brief reads file and puts text in the buffer
 * 
 * @param[in] name name of file with text
 * @param[out] out_size the real number of bytes
 * @return char* that need to free -- dynamic memory
 */
char* ReadFromFile(const char* name, size_t* out_size) {

    my_assert(out_size != NULL, NULL);
    my_assert(name != NULL, NULL);

    FILE* file = fopen(name, "rb");
    my_assert(file != NULL, NULL);

    struct stat file_info = {0};
    int fd = fileno(file);
    int f_stat = fstat(fd, &file_info);
    my_assert(f_stat == 0, NULL);
    size_t file_size = (size_t)file_info.st_size;


    char* buffer = (char*)calloc(file_size + 5, sizeof(char));
    my_assert(buffer != NULL, NULL);

    *out_size = fread(buffer, sizeof(char), file_size , file);
    buffer[*out_size] = '\0';
     

    fclose(file);

    return buffer;
}

/**
 * @brief adds label to table of labels
 * 
 * @param[in, out] Case structure with label's table and current number of labels
 * @param[in] name name of founded label
 * @param[in] address label's
 */
void add_label(LabelsCase* Case, const char* name, size_t address) {
    my_assert(Case != NULL,);
    my_assert(name != NULL,);
    my_assert(Case->count < MAX_LABELS,);

    Case->labels[Case->count].address = address;
    strcpy(Case->labels[Case->count].name, name);

    (Case->count)++;
}

/**
 * @brief adds label to table of labels
 * 
 * @param[in, out] Case structure with label's table and current number of labels
 * @param[in] name name of label that need to find
 * @param[in] address label's address
 * @return int label's address if founded else -1
 */
int find_label(const LabelsCase* Case, const char* name) {
    my_assert(Case != NULL, ERROR);
    my_assert(name != NULL, ERROR);

    for (size_t i = 0; i < Case->count; i++) {
        if (strcmp(name, Case->labels[i].name) == 0) {
            return Case->labels[i].address;
        }
    }
    return NOT_FOUNDED;
}

/**
 * @brief find command by its name
 * 
 * @param[in] name name of command 
 * @return CommandInfo* pointer on structure with command's characteristic
 */
CommandInfo* FindCommand(const char* name) {
    my_assert(name != 0, NULL);
    size_t size_arr = sizeof(all_commands) / sizeof(CommandInfo);

    for (size_t i = 0; i < size_arr; i++) {
        if (strcmp(all_commands[i].name, name) == 0) {
            return all_commands + i;
        }
    }
    return NULL;
}

/**
 * @brief starts work with processor
 * 
 * @param[in, out] ass_main pointer on structure with project data
 * @param[in, out] state pointer on structure with assembler's characteristic
 * @param[in] before_assem name of file with assembler's code
 */
void start_work(project* ass_main, AsmState* state, const char* before_assem) {
    my_assert(ass_main != NULL,);
    my_assert(state != NULL,);
    my_assert(before_assem != NULL,);

    ass_main->file_write = fopen(after_ass, "wb");
    my_assert(ass_main->file_write != NULL,);

    ass_main->buffer = ReadFromFile(before_assem, &ass_main->out_size);   

    ass_main->index = SplitLines(ass_main->buffer, ass_main->out_size, &ass_main->nLines);


    state->pass = FIRST_PASS; 
    state->bytecode = (StackElem_t*)calloc(ass_main->nLines*2 + 1, sizeof(StackElem_t));
}

/**
 * @brief finishes work
 * 
 * @param[in, out] state pointer on structure with assembler's characteristic
 * @param[in, out] ass_main pointer on structure with project data
 */
void finish_work(AsmState* state, project* ass_main) {
    my_assert(state != NULL,);
    my_assert(ass_main != NULL,);
    my_assert(ass_main->file_write != NULL,);

    fclose(ass_main->file_write); 

    free(state->bytecode);
    free(ass_main->index);
    free(ass_main->buffer);
}
