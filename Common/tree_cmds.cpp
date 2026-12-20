#include "Tree_cmds.h"

void init_project(Parser* project) {
    my_assert(project,);

    project->vars = {0};
    VarTableInit(&project->vars, 10);

    project->num_tokens = 0;
    project->pos = 0;
    project->root = 0; 

    project->loop_deepth = 0;
    project->in_func = false;

    project->buffer = ReadFromFile(READ_FILE, &project->file_size);

    project->tokens = (Node_t**)calloc(project->file_size + 1, sizeof(Node_t*));
    my_assert(project->tokens,);

    project->tok_capacity = project->file_size + 1;

    project->has_error = false;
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
    my_assert(name != NULL, 0);

    FILE* file = fopen(name, "rb");
    my_assert(file != NULL, 0);


    struct stat file_info = {0};  //get size of file
    int fd = fileno(file);

    int get_stat = fstat(fd, &file_info);
    my_assert(get_stat == 0, NULL);

    size_t file_size = (size_t)file_info.st_size;

    char* buffer = (char*)calloc(file_size + 5, sizeof(char));
    my_assert(buffer != NULL, NULL);

    *out_size = fread(buffer, sizeof(char), file_size , file);
    buffer[*out_size] = '\0';


    fclose(file);

    return buffer;
}

void destroy_project(Parser* project) {
    my_assert(project,);

    if (project->root != NULL)
        DestroyBranch(project->root);

    free(project->tokens);
    project->tokens = NULL;
    project->num_tokens = 0;
    
    project->has_error = false;
    project->in_func = false;

    project->loop_deepth = 0;
    project->pos = 0;
    project->file_size = 0;
    project->tok_capacity = 0;

    VarTableDtor(&project->vars);

    if(project->buffer)
        free(project->buffer);
}

//--------------------------------------------------- VAR FUNCTIONS ---------------------------------------

errors VarTableInit(VarTable* table, size_t capacity) {
    my_assert(table != NULL, ERR_NULL_PTR);

    table->names = (char**)calloc(capacity, sizeof(char*));
    my_assert(table->names, ERR_NO_MEMORY);

    table->capacity = capacity;
    table->size = 0;

    return ERR_OK;
}

errors VarTableDtor(VarTable* table) {
    my_assert(table != NULL, ERR_NULL_PTR);

    for (size_t i = 0; i < table->size; i++)
        free(table->names[i]);

    free(table->names);

    table->capacity = 0;
    table->size = 0;

    return ERR_OK;
}

errors AddVar(VarTable* table, const char* name, ssize_t* index) {
    my_assert(table, ERR_NULL_PTR);
    my_assert(name, ERR_NULL_PTR);
    my_assert(index, ERR_NULL_PTR);

    for (size_t i = 0; i < table->size; i++) {
        if (strcmp(name, table->names[i]) == 0) {
            (*index) = i;
            return ERR_OK;
        }
    }

    if (table->capacity <= table->size) {
        char** temp = 0;

        temp = (char**)realloc(table->names, sizeof(char*)*(table->capacity*2 + 1));
        my_assert(temp, ERR_NO_MEMORY);

        table->capacity = table->capacity*2 + 1;

        table->names = temp;
    }

    table->names[table->size] = strdup(name);
    my_assert(table->names[table->size], ERR_NO_MEMORY);

    (*index) = table->size;
    table->size++;

    return ERR_OK;
}

size_t FindVar(VarTable* vars,  const char* name) {
    my_assert(vars, 404);
    my_assert(name, 404);

    for (size_t i = 0; i < vars->size; i++) {
        if (strcmp(vars->names[i], name) == 0) 
            return i;
    }
    ssize_t index = 0;
    AddVar(vars, name, &index);

    return index;
}


/**
 * @brief finds op in the table by it's number
 * 
 * @param[in] type number of op in enum op_type
 * @return ssize_t index in OP_TABLE, -1 if not_founded
 */
ssize_t find_op_by_type(op_type type) {
    size_t size = sizeof(OP_TABLE) / sizeof(OP_TABLE[0]);
    for (size_t i = 0; i < size; i++) {
        if (type == OP_TABLE[i].type)
            return i;
    }
    return NOT_FOUNDED;
}

/**
 * @brief finds op in the table by it's name 
 * 
 * @param[in] name name of op 
 * @return ssize_t index in OP_TABLE, -1 if not_founded
 */
ssize_t find_op_by_name(const char* name) {
    my_assert(name, NOT_FOUNDED);

    size_t size = sizeof(OP_TABLE) / sizeof(OP_TABLE[0]);
    for (size_t i = 0; i < size; i++) {
        if (strcmp(name, OP_TABLE[i].name) == 0) {
            return i;
        }
    }
    return NOT_FOUNDED;
}

//-------------------------------------------------- NODE FUNCTIONS --------------------------------------------

Node_t* NewNode(un_val value, Node_t* left, Node_t* right) {
    //некоторые узлы могут быть без сыновей, поэтому нет ассертов

    Node_t* node = (Node_t*)calloc(1, sizeof(Node_t));
    my_assert(node, NULL);

    switch(value.type) {

        case OP:
            node->val.num = NAN;
            node->val.op = value.op;
            node->val.index = -1;
            node->val.type = OP;

            break;

        case VAR:
            node->val.num = NAN;
            node->val.op = NO_OP;
            node->val.index = value.index;
            node->val.type = VAR;

            break;

        case NUM:
            node->val.num = value.num;
            node->val.op = NO_OP;
            node->val.index = -1;
            node->val.type = NUM;

            break;
    }
    node->left_son = left;
    node->right_son = right;

    if(node->left_son) 
        node->left_son->parent = node;
    
    if(node->right_son) 
        node->right_son->parent = node;

    return node;
}

Node_t* NewNum(double num) {

    un_val value = {};
    value.type = NUM;
    value.num = num;

    return NewNode(value, NULL, NULL);
}


Node_t* NewVar(const char* name, VarTable* vars) {
    my_assert(name, NULL);
    my_assert(vars, NULL);

    un_val value = {};
    value.type = VAR;

    AddVar(vars, name, &value.index);
    
    return NewNode(value, NULL, NULL);
}


Node_t* NewOp(op_type op, Node_t* left, Node_t* right) {

    un_val value = {};
    value.type = OP;
    value.op = op;

    return NewNode(value, left, right);
}

errors DeleteNode(Node_t* node) {
    my_assert(node, ERR_NULL_PTR);

    if (node->parent != NULL) {
        if (node->parent->left_son == node) node->parent->left_son = NULL;
        if (node->parent->right_son == node) node->parent->right_son = NULL;
    }
        
    if (node->left_son != NULL) 
        node->left_son->parent = NULL;
    
    if (node->right_son != NULL) 
        node->right_son->parent = NULL;


    node->val.index = -1;
    node->val.num = NAN;
    node->val.op = NO_OP;

    node->left_son = NULL;
    node->right_son = NULL;
    node->parent = NULL;

    free(node);

    return ERR_OK;
}

//очищает ветку дерева(удаляет)
errors DestroyBranch(Node_t* node) {
    my_assert(node != NULL, ERR_NULL_PTR);

    errors err = ERR_OK;

    if (node->left_son != NULL)
        err = DestroyBranch(node->left_son);
    if (node->right_son != NULL)
        err = DestroyBranch(node->right_son);

    err = DeleteNode(node);

    return err;
}

//-------------------------------------------------------- VERIFY ---------------------------------------

errors NodeVerify(const Node_t* node, const VarTable* vars, size_t* visited) {
    if (node == NULL) 
        return ERR_OK;

    if (visited != NULL) {
        (*visited)++;
        if (*visited > MAX_TREE_NODES)
            return ERR_TREE_CYCLE;
    }

    switch(node->val.type) {

        case NUM:
            if (node->left_son || node->right_son)
                return ERR_INVALID_CHILDREN;
            break;

        case VAR:
            if (node->left_son || node->right_son)
                return ERR_INVALID_CHILDREN;
            if (!vars || node->val.index >= vars->size) {
                return ERR_BAD_VAR_IDX;
            }
            break;

        case OP:
            if (!node->left_son && !node->right_son)
                return ERR_INVALID_CHILDREN;
            break;

        default:
            return ERR_UNKNOWN_NODE_TYPE;
    }

    errors err_left = NodeVerify(node->left_son, vars, visited);

    if (err_left != ERR_OK) 
        return err_left;

    return NodeVerify(node->right_son, vars, visited);
}

errors LangVerify(const Parser* parser) {
    if (parser == NULL)
        return ERR_NULL_PTR;
        
    if (!parser->root)
        return ERR_OK;

    if (parser->buffer != NULL && parser->root != NULL) 
        return ERR_NOT_DESTROYED;
    
    if (parser->tokens == NULL)
        return ERR_NO_MEMORY;

    if (parser->vars.capacity < parser->vars.size)
        return ERR_WRONG_CAPACITY;

    if (parser->vars.names == NULL)
        return ERR_NO_MEMORY;

    size_t visited = 0;
    return NodeVerify(parser->root, &parser->vars, &visited);
}

//----------------------------------------------------- SIMPLIFY ---------------------------------------------

bool is_var_in_branch(const Node_t* node, ssize_t var_idx) {
    if (!node) return false;
    my_assert(var_idx != -1, false);
    
    if (node->val.type == VAR && node->val.index == var_idx)
        return true;
    
    bool in_left = is_var_in_branch(node->left_son, var_idx);
    if (in_left)
        return in_left;
    
    return is_var_in_branch(node->right_son, var_idx);   
}

Node_t* Simplify(Node_t* root) {
    my_assert(root, NULL);

    bool changed = false;

    do {
        changed = false;
        root = SimplifyNode(root, &changed);

    } while(changed);

    return root;
}

Node_t* SimplifyNode(Node_t* node, bool* changed) {
    my_assert(changed, NULL);

    if (node == NULL) 
        return node;

    if (node->left_son) {
        node->left_son = SimplifyNode(node->left_son, changed);
        node->left_son->parent = node;
    }
        
    if (node->right_son) {
        node->right_son = SimplifyNode(node->right_son, changed);
        node->right_son->parent = node;
    }

    node = ConstFold(node, changed);
    if (node->val.type == VAR || node->val.type == NUM)
        return node;

    return SimpleOp(node, changed);
}

Node_t* SimpleOp(Node_t* node, bool* changed) {
    my_assert(changed, NULL);
    
    switch(node->val.op) {

        case ADD:
            if (node->left_son->val.type == NUM && is_zero(node->left_son->val.num)) 
                return ReplaceWithSon(node, node->right_son, changed);

            if (node->right_son->val.type == NUM && is_zero(node->right_son->val.num))
                return ReplaceWithSon(node, node->left_son, changed);

            break;

        case SUB:
            if (node->right_son->val.type == NUM && is_zero(node->right_son->val.num))
                return ReplaceWithSon(node, node->left_son, changed);

            break;

        case MUL:
            if (node->left_son->val.type == NUM && is_equal(node->left_son->val.num, 1.0)) 
                return ReplaceWithSon(node, node->right_son, changed);

            if (node->right_son->val.type == NUM && is_equal(node->right_son->val.num, 1.0))
                return ReplaceWithSon(node, node->left_son, changed);
            

            if (node->left_son->val.type == NUM && is_zero(node->left_son->val.num))
                return ReplaceWithNum(node, 0, changed);

            if (node->right_son->val.type == NUM && is_zero(node->right_son->val.num))
                return ReplaceWithNum(node, 0, changed);

            break;

        case DIV:
            if (node->left_son->val.type == NUM && is_zero(node->left_son->val.num))
                return ReplaceWithNum(node, 0, changed);

            if (node->right_son->val.type == NUM && is_zero(node->right_son->val.num))
                printf(RED "Dividing on 0!!!\n" RESET);


            if (node->right_son->val.type == NUM && is_equal(node->right_son->val.num, 1.0))
                return ReplaceWithSon(node, node->left_son, changed);

            break;


        case SQRT:
        case SIN:
        case SH:
        case TG:
        case TH:
        case ARCSH:
        case ARCSIN:
        case ARCTG:
        case ARCTH:

            if (node->left_son && node->left_son->val.type == NUM && is_zero(node->left_son->val.num))
                return ReplaceWithNum(node, 0, changed);

            if (node->right_son && node->right_son->val.type == NUM && is_zero(node->right_son->val.num))
                return ReplaceWithNum(node, 0, changed);

            break;

        case LN:
            if ((node->left_son && node->left_son->val.type == NUM && node->left_son->val.num <= 0) || 
                (node->right_son && node->right_son->val.type == NUM && node->right_son->val.num <= 0))
                printf(RED "LN ODZ!!!\n" RESET);

            if (node->left_son && node->left_son->val.type == NUM && is_equal(node->left_son->val.num, 1))
                return ReplaceWithNum(node, 0, changed);

            if (node->right_son && node->right_son->val.type == NUM && is_equal(node->right_son->val.num, 1))
                return ReplaceWithNum(node, 0, changed);

            break;

        case LOG:
            if ((node->right_son->val.type == NUM && node->right_son->val.num <= 0) || 
                (node->left_son->val.type == NUM && (node->left_son->val.num <= 0 || is_equal(node->left_son->val.num, 1))))
                printf(RED "LOG ODZ!!!\n" RESET);

            if (node->right_son->val.type == NUM && is_equal(node->right_son->val.num, 1))
                return ReplaceWithNum(node, 0, changed);

            break;

        
        case POWER:
            if (node->left_son->val.type == NUM && node->right_son->val.type == NUM &&
                is_zero(node->left_son->val.num) && is_zero(node->right_son->val.num))
                printf(RED "0^0\n" RESET);

            else {
                if (node->left_son->val.type == NUM && is_equal(node->left_son->val.num, 1))
                    return ReplaceWithNum(node, 1, changed);
                if (node->left_son->val.type == NUM && is_zero(node->left_son->val.num))
                    return ReplaceWithNum(node, 0, changed);

                if (node->right_son->val.type == NUM && is_zero(node->right_son->val.num))
                    return ReplaceWithNum(node, 1, changed);
                if (node->right_son->val.type == NUM && is_equal(node->right_son->val.num, 1))
                    return ReplaceWithSon(node, node->left_son, changed);
            }
            break;
        
        case COS:
        case CH:
            
            if (node->left_son && node->left_son->val.type == NUM && is_equal(node->left_son->val.num, 0))
                return ReplaceWithNum(node, 1, changed);

            if (node->right_son && node->right_son->val.type == NUM && is_equal(node->right_son->val.num, 0))
                return ReplaceWithNum(node, 1, changed);

            break;

        default:
            return node;
    }
    return node;
}

Node_t* ReplaceWithSon(Node_t* node, Node_t* alive, bool* changed) {
    my_assert(node, NULL);
    my_assert(alive, NULL);
    my_assert(changed, NULL);

    if (node->left_son == alive)
        node->left_son = NULL;

    else if (node->right_son == alive)
        node->right_son = NULL;
    
    alive->parent = node->parent;
    DestroyBranch(node);
    *changed = true;

    return alive;
}

Node_t* ReplaceWithNum(Node_t* node, double num, bool* changed) {
    my_assert(node, NULL);
    my_assert(changed, NULL);

    Node_t* parent = node->parent;
    DestroyBranch(node);

    Node_t* res = _NUM(num);
    res->parent = parent;
    *changed = true;

    return res;
}

Node_t* ConstFold(Node_t* node, bool* changed) {
    my_assert(node, NULL);
    my_assert(changed, NULL);

    if (node->left_son && node->right_son && node->left_son->val.type == NUM && node->right_son->val.type == NUM) {
        double l = node->left_son->val.num;
        double r = node->right_son->val.num;
        
        switch(node->val.op) {

            case ADD:
                return ReplaceWithNum(node, l + r, changed);

            case SUB:
                return ReplaceWithNum(node, l - r, changed);

            case MUL:
                return ReplaceWithNum(node, l * r, changed);

            case DIV:
                if (!is_zero(r)) {
                    double res = l / r;
                    
                    if (is_equal(round(res), res))
                        return ReplaceWithNum(node, round(res), changed);

                    else if (!is_equal(round(l), l) || !is_equal(round(r), r)) 
                        return ReplaceWithNum(node, res, changed);
                }
                break;

            case OP_JE:
                return ReplaceWithNum(node, (int)(l == r), changed);

            case OP_JNE:
                return ReplaceWithNum(node, (int)(l != r), changed);

            case OP_JA:
                return ReplaceWithNum(node, (int)(l < r), changed);

            case OP_JAE:
                return ReplaceWithNum(node, (int)(l <= r), changed);

            case OP_JB:
                return ReplaceWithNum(node, (int)(l > r), changed);

            case OP_JBE:
                return ReplaceWithNum(node, (int)(l >= r), changed);

            default:
                break;
        }
    }
    return node;
}

//------------------------------------------------- COUNTING ------------------------------------------

double CountVal(const Node_t* node, ssize_t var_idx, double x0) {
    my_assert(node, NAN);

    if (node->val.type == NUM)
        return node->val.num;

    if (node->val.type == VAR)
        return x0;

    return CountOpTree(node, var_idx, x0);
}

double CountOpTree(const Node_t* node, ssize_t var_idx, double x0) {
    my_assert(node, NAN);
    
    switch(node->val.op) {

        case ADD:
            return CountVal(node->left_son, var_idx, x0) + CountVal(node->right_son, var_idx, x0);

        case SUB:
            return CountVal(node->left_son, var_idx, x0) - CountVal(node->right_son, var_idx, x0);

        case MUL:
            return CountVal(node->left_son, var_idx, x0) * CountVal(node->right_son, var_idx, x0);

        case DIV:
            return CountVal(node->left_son, var_idx, x0) / CountVal(node->right_son, var_idx, x0);

        case POWER:
            return pow(CountVal(node->left_son, var_idx, x0), CountVal(node->right_son, var_idx, x0));

        case LOG:
            return log(CountVal(node->right_son, var_idx, x0)) / log(CountVal(node->left_son, var_idx, x0));

        case MOD: {
            double l = CountVal(node->left_son, var_idx, x0);
            double r = CountVal(node->right_son, var_idx, x0);
            return l - floor(l / r)*r;
        }


        case SQRT:
            return sqrt(CountVal(node->left_son, var_idx, x0));

        case LN:
            return log(CountVal(node->left_son, var_idx, x0));

        case SIN:
            return sin(CountVal(node->left_son, var_idx, x0));

        case COS:
            return cos(CountVal(node->left_son, var_idx, x0));

        case TG:
            return tan(CountVal(node->left_son, var_idx, x0));

        case CTG:
            return 1 / tan(CountVal(node->left_son, var_idx, x0));

        case SH:
            return sinh(CountVal(node->left_son, var_idx, x0));

        case CH:
            return cosh(CountVal(node->left_son, var_idx, x0));

        case TH:
            return tanh(CountVal(node->left_son, var_idx, x0));

        case CTH:
            return 1 / tanh(CountVal(node->left_son, var_idx, x0));

        case ARCSIN:
            return asin(CountVal(node->left_son, var_idx, x0));

        case ARCCOS:
            return acos(CountVal(node->left_son, var_idx, x0));

        case ARCTG:
            return atan(CountVal(node->left_son, var_idx, x0));

        case ARCCTG:
            return 1.57079632 - atan(CountVal(node->left_son, var_idx, x0));

        case ARCSH:
            return asinh(CountVal(node->left_son, var_idx, x0));

        case ARCCH:
            return acosh(CountVal(node->left_son, var_idx, x0));

        case ARCTH:
            return atanh(CountVal(node->left_son, var_idx, x0));

        case ARCCTH:
            return atanh(1.0 / CountVal(node->left_son, var_idx, x0));

        case ABS:
            return fabs(CountVal(node->left_son, var_idx, x0));

        case SGN: {
            double temp = CountVal(node->left_son, var_idx, x0);
            if (fabs(temp) == 0) return 0;
            return (temp > 0 ? 1 : -1);
        }
        default:
            CHECK_POINT;
            printf(RED "UNKNOWN FUNCTION\n" RESET);
            break;
    }
    return NAN;
}

//
void CollectLocals(Node_t* node, LocalTable* table) {
    my_assert(table,)
    if (!node)
        return;

    if (node->val.type == OP) {

        if (node->val.op == OP_FUNC) {
            return;
        }

        if (node->val.op == OP_CALL) {
            CollectLocals(node->right_son, table);
            return;
        }
    }

    bool new_var = true;

    if (node->val.type == VAR) {

        for (size_t i = 0; i < table->size; i++) {

            if (node->val.index == table->var_ids[i]) {
                new_var = false;
                break;
            }
        }

        if (new_var) {
            table->var_ids[table->size++] = node->val.index;
        }
    }

    CollectLocals(node->left_son, table);
    CollectLocals(node->right_son, table);
}

ssize_t FindLocalVar(const LocalTable* table, size_t var_idx) {
    my_assert(table, NOT_FOUNDED);

    for (size_t i = 0; i < table->size; i++) {
        if (table->var_ids[i] == var_idx) 
            return i;
    }

    return NOT_FOUNDED;
}