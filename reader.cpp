#include "tree.h"
#include "reader.h"

op_arr operands_array[] = {
    { "+", PLUS  },
    { "-", MINUS },
    { "/", DIV   },
    { "*", MUL   },
    { "^", POW   },
};

var_arr vars_array[] = {
    {"x", X},
    {"y", Y},
    {"z", Z},
};

const uint8_t ops_arr_size  = sizeof(operands_array) / sizeof(operands_array[0]);
const uint8_t vars_arr_size = sizeof(vars_array) / sizeof(vars_array[0]);

void write_preorder(tree_node* pointer_on_root, FILE* file_pointer) {
    assert(pointer_on_root != NULL); 
    assert(file_pointer    != NULL);

    fputc('(', file_pointer);

    if (pointer_on_root == NULL) {
        fputc('#', file_pointer);
        fputc(')', file_pointer);

        return;
    }   

    else { 
        switch (pointer_on_root->type) {
            case OPERAND:
                fprintf(file_pointer, "%s", operands_array[(pointer_on_root->value.op - 1)]);

                break;

            case VARIABLE:  
                fprintf(file_pointer, "%s", vars_array[pointer_on_root->value.var].var_str);

                break;

            case CONSTANTA:
                fprintf(file_pointer, "%lf", pointer_on_root->value.num);

                break;

            case DESTR_TYPE:
            case INIT_TYPE:
            default:
                printf(RED "Вы попали в ветку с destr_type, init_type, default. на данный момент это необработанный случай\n" RESET);
                abort();
                
                break;
        }
    }

    write_preorder(pointer_on_root->left, file_pointer);
    write_preorder(pointer_on_root->right, file_pointer);

    fputc(')', file_pointer);
}

tree* restore_tree_by_preorder(const char* preorder_string, size_t preorder_string_size) {
    assert(preorder_string != NULL);

    tree* restored_tree = (tree *)calloc(1, sizeof(tree));

    if (restored_tree == NULL)                { return NULL; }
    if (initialize_tree(restored_tree) != OK) { return NULL; }

    restore_node(restored_tree, preorder_string, preorder_string_size, THE_OLDEST, LEFT);
    return restored_tree;
}

potential_error restore_node(tree*  restored_tree,        const char* preorder_string, 
                             size_t preorder_string_size, tree_node*  parent, side side)
{
    assert(restored_tree   != NULL);
    assert(preorder_string != NULL);
                                
    static size_t position  = 0;
    static int    iteracion = 0;

    printf(PURPLE "\nIteracion numero: <%d>\n" RESET, iteracion);
    iteracion++;
    printf(BLUE "pos: <%zu>, symbol: <%c>, rest: <%s>\n" RESET, position, preorder_string[position], preorder_string + position);

    assert(restored_tree != NULL && restored_tree != POISON_TREE && preorder_string != NULL);
    assert(position < preorder_string_size);
    
    if (preorder_string[position] == ')') {  
        printf(RED "Всё, приехали!\n" RESET);        // листок!
        // position++;                                     // съели )
        return OK;
    }
 
    assert(preorder_string[position] == '(');
    position++; // съели (

    char buffer[MAX_CARD_LENGTH] = {};
    int  symbols_read  = 0;
    int  sscanf_status = sscanf((preorder_string + position), "%63[^()]%n", buffer, &symbols_read);

    printf(ORANGE "buffer contains: <%s>\n" RESET, buffer);

    if (sscanf_status == 1) {
        position += (size_t)symbols_read;

        tree_node* node = create_node(restored_tree, buffer);

        if (node == NULL) { 
            printf(RED "create_node отработал с ошибкой и вернул Null!\n" RESET); 

            return CREATE_NODE_ERR; 
        }

        if (parent == THE_OLDEST) { 
            printf(GREEN "попали в ветку parent == THE_OLDEST\n" RESET);

            node->parent = THE_OLDEST;
            restored_tree->root = node;
        }

        else if (parent != THE_OLDEST && parent != NULL) {
            printf(DARK_PURPLE "Попали в ветку подключения узла к родителю\n" RESET);

            potential_error connect_node_status = connect_node(parent, node, side); 
            if (connect_node_status != OK) { printf("connect node status: <%d>\n", connect_node_status); return connect_node_status; }
        }

        else { printf(YELLOW "parrent = NULL!\n" RESET); }

        printf(YELLOW "Иду восстанавливать левое дитё\n" RESET);
        potential_error restore_left_node = restore_node(restored_tree, preorder_string, preorder_string_size, node, LEFT);
        if (restore_left_node != OK) { printf("restore left node status: <%d>\n", restore_left_node); return restore_left_node; }

        printf(YELLOW "Иду восстанавливать правое дитё\n" RESET);
        potential_error restore_right_node = restore_node(restored_tree, preorder_string, preorder_string_size, node, RIGHT);
        if (restore_right_node != OK) { printf("restore right node status: <%d>\n", restore_right_node); return restore_right_node; }
        
        assert(preorder_string[position] == ')');
        position++; // съели ')'

        return OK;
    }

    else { printf(RED "SSCANF отработал с кодом != -1, код: <%d>!\n" RESET, sscanf_status);  return SCANF_ERR; }
}

tree_node* create_node(tree* ptr_on_tree, char* buffer) {
    tree_node* created_node = (tree_node *)calloc(1, sizeof(tree_node));

    assert(ptr_on_tree != NULL);
    assert(buffer != NULL);

    for (uint8_t i = 0; i < ops_arr_size; i++) {
        if (strcmp(buffer, operands_array[i].op) == 0) {
            created_node = create_op(ptr_on_tree, operands_array[i].op_enum);

            return created_node;
        }
    }

    for (uint8_t i = 0; i < vars_arr_size; i++) {
        if (strcmp(buffer, vars_array[i].var_str) == 0) {
            created_node = create_var(ptr_on_tree, vars_array[i].var_enum);

            return created_node;
        }
    }

    char* end_ptr = NULL;
    double strtod_num = strtod(buffer, &end_ptr);

    if (end_ptr != NULL) { 
        printf("получившееся число: <%lf>\n", strtod_num); 
        created_node = create_num(ptr_on_tree, strtod_num);
    }

    return created_node;
}

char* restore_preorder(const char* filename, size_t* preorder_string_size) {
    struct stat file_info = {};
    int stat_status = stat(filename, &file_info);
    if (stat_status != 0) { return NULL; }

    assert(filename != NULL);
    int file_descr = open(filename, O_RDONLY);
    if (file_descr < 0) { return NULL; }

    *preorder_string_size = (size_t)file_info.st_size;
    char* preorder_string = (char *)calloc(*preorder_string_size + 1, sizeof(char));
    printf(GREEN "st_size что вернул? = <%zu>\n" RESET, *preorder_string_size);

    SSIZE_T read_bytes = read(file_descr, preorder_string, *preorder_string_size);

    preorder_string[*preorder_string_size] = '\0';
    
    if (read_bytes == -1) { perror("read"); }
    printf(BLUE "read_bytes = <%zd>\n" RESET, read_bytes);

    close(file_descr);

    size_t write = 0;
    size_t i = 0;

    printf(BLUE "<%s> preorder_string before deleting backspaces\n" RESET, preorder_string);

    for (; i <= *preorder_string_size && preorder_string[i] != '\0'; i++) {
        if (preorder_string[i] != ' ') {
            preorder_string[write++] = preorder_string[i];
        }
    }

    while (write <= *preorder_string_size) {
        preorder_string[write] = '\0';
        write++;
    }

    printf(BLUE "<%s> preorder_string after deleting backspaces\n" RESET, preorder_string);

    return preorder_string;
}