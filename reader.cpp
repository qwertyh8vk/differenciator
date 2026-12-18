#include "tree.h"
#include "reader.h"
#include "infix.h"

op_arr operands_array[] = {
    { "+",   1, PLUS  },
    { "-",   1, MINUS },
    { "*",   1, MUL   },
    { "/",   1, DIV   },
    { "^",   1, POW   },
    { "log", 3, LOG   }, 
    { "sin", 3, SIN   }, 
    { "cos", 3, COS   }, 
    { "tg",  2, TG    }, 
    { "ctg", 3, CTG   }, 
    { "ln",  2, LN    }, 
    { "exp", 3, EXP   }, 
};

var_arr vars_array[] = {
    { "x", 1, X },
    { "y", 1, Y },
    { "z", 1, Z },
};

const uint8_t ops_arr_size   = sizeof(operands_array) / sizeof(operands_array[0]);
const uint8_t vars_arr_size  = sizeof(vars_array) / sizeof(vars_array[0]);

tree* restore_tree_by_preorder(const char* infix_string, size_t infix_string_size) {
    assert(infix_string != NULL);

    tree* restored_tree = (tree *)calloc(1, sizeof(tree));

    if (restored_tree == NULL)                { return NULL; }
    if (initialize_tree(restored_tree) != OK) { return NULL; }

    restored_tree->root = full_parse(infix_string, infix_string_size);

    return restored_tree;
}

char* read_string_from_file(const char* filename, size_t* infix_string_size) {
    assert(filename != NULL);

    potential_error get_file_size_status = get_file_size(filename, infix_string_size);
    if (get_file_size_status != OK) { return NULL; }

    int file_descr = open(filename, O_RDONLY);
    if (file_descr < 0) { return NULL; }

    char* infix_string = (char *)calloc(*infix_string_size + 1, sizeof(char));
    printf(GREEN "st_size что вернул? = <%zu>\n" RESET, *infix_string_size);

    ssize_t read_bytes = read(file_descr, infix_string, *infix_string_size);
    infix_string[*infix_string_size] = '\0';
    if (read_bytes == -1) { perror("read"); }

    printf(BLUE "read_bytes = <%zd>\n" RESET, read_bytes);
    close(file_descr);

    return infix_string;
}

potential_error get_file_size(const char* filename, size_t* file_size) {
    struct stat file_info = {};

    int stat_status = stat(filename, &file_info);
    if (stat_status != 0) { return STAT_ERR; }
    *file_size = (size_t)file_info.st_size;

    return OK;
}

char* remove_spaces(char* string, size_t string_size) {
    assert(string != NULL);

    size_t write = 0;
    size_t i = 0;

    printf(BLUE "<%s> string before deleting backspaces\n" RESET, string);

    for (; i <= string_size && string[i] != '\0'; i++) {
        if (string[i] != ' ') {
            string[write++] = string[i];
        }
    }

    while (write <= string_size) {
        string[write] = '\0';
        write++;
    }

    printf(BLUE "<%s> string after deleting backspaces\n" RESET, string);

    return string;
}