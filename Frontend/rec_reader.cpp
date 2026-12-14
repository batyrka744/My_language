#include "Rec_reader.h"



void RecReading(Parser* project) {
    my_assert(project,);

    project->pos = 0;
    project->root = GetGrammar(project);
}

Node_t* GetGrammar(Parser* project) {
    my_assert(project, NULL);

    Node_t* val = GetExpression(project);

    /*if (project->buffer[project->pos] != '$')
        SyntaxError();*/

    project->pos++;
    return val;
}

Node_t* GetExpression(Parser* project) {
    my_assert(project, NULL);

    Node_t* val = GetTerm(project);

    while (project->buffer[project->pos] == '+' || project->buffer[project->pos] == '-') {
        char op = project->buffer[project->pos];
        project->pos++;

        Node_t* val2 = GetTerm(project);

        if (op == '+')
            val = _ADD(val, val2);
        else
            val = _SUB(val, val2);
    }
    return val;
}

Node_t* GetTerm(Parser* project) {
    my_assert(project, NULL);

    Node_t* val = GetPower(project);
    while (project->buffer[project->pos] == '*' || project->buffer[project->pos] == '/') {
        char op = project->buffer[project->pos];
        project->pos++;

        Node_t* val2 = GetPower(project);
        
        if (op == '*')
            val = _MUL(val, val2);
        else { 
            if (val2->val.type == NUM && val2->val.num == 0) {
                printf(RED "division by 0\n" RESET);
                return val2;
            }
            val = _DIV(val, val2); 
        }
    }
    return val;
}

Node_t* GetPower(Parser* project) {
    my_assert(project, NULL);

    Node_t* val = GetPrimary(project);
    while (project->buffer[project->pos] == '^') {
        //char op = project->buffer[project->pos];
        project->pos++;

        Node_t* val2 = GetPrimary(project);
        
        val = NewOp(POWER, val, val2);
    }
    return val;
}

Node_t* GetPrimary(Parser* project) {
    my_assert(project, NULL);

    if (project->buffer[project->pos] == '(') {

        project->pos++;
        Node_t* val = GetExpression(project);

        if (project->buffer[project->pos] != ')')
            SyntaxError();

        project->pos++;
        return val;
    }

    if (project->buffer[project->pos] == '-') {
        project->pos++;
        return _MUL(_NUM(-1), GetPrimary(project));
    }
    
    if (isalpha(project->buffer[project->pos]) || project->buffer[project->pos] == '_')
        return GetVarOrFunc(project);

    return GetNumber(project);
}

Node_t* GetNumber(Parser* project) {
    my_assert(project, NULL);

    var_t val = 0;
    
    int old_p = project->pos;
    int points = 0;
    int k = 10;

    while (('0' <= project->buffer[project->pos] && project->buffer[project->pos] <= '9') || 
            (points < 2 && project->buffer[project->pos] == '.')) {

        if ((points < 2 && project->buffer[project->pos] == '.')) {
            points++;
            continue;

        } else if (points == 0) {
            val = val*10  + project->buffer[project->pos] - '0';
            project->pos++;

        } else  {
            val = val + (project->buffer[project->pos] - '0') / k;
            k *= 10;
        }
    }

    if (project->pos == old_p)
        SyntaxError();

    return _NUM(val);
}

Node_t* GetVarOrFunc(Parser* project) {
    my_assert(project, NULL);

    char name[LEN] = "";

    ReadWord(project, name);

    if (project->buffer[project->pos] != '(') 
        return _VAR(name, &project->vars);
    
    project->pos++;

    Node_t* left = GetExpression(project);
    Node_t* right = NULL;

    if (project->buffer[project->pos] == ',') {
        project->pos++;
        right = GetExpression(project);
    }

    if (project->buffer[project->pos] != ')')
        SyntaxError();

    project->pos++;
    ssize_t founded = find_op_by_name(name);
    my_assert(founded >= 0, NULL);

    return NewOp(OP_TABLE[founded].type, left, right);
}

void ReadWord(Parser* project, char* str) {
    my_assert(project,);
    my_assert(str,);

    if (!isalpha(project->buffer[project->pos]) && project->buffer[project->pos] != '_')
        SyntaxError();

    for (size_t i = 0; isalnum(project->buffer[project->pos]) || project->buffer[project->pos] == '_'; i++) {
        str[i] = project->buffer[project->pos];
        project->pos++;
    }
}

void SyntaxError() {
    printf(RED "Syntax Error\n" RESET);
    exit(-1);
}

