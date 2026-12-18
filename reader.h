#include <errno.h>
#include <stdio.h>

typedef struct {
    const char*  op_str;
    size_t       op_str_len;
    my_operator  op_enum;
} op_arr;

typedef struct {
    const char*  var_str;
    size_t       var_str_len;
    vars         var_enum;
} var_arr;

extern op_arr  operands_array[];
extern var_arr vars_array[];

extern const uint8_t ops_arr_size;
extern const uint8_t vars_arr_size;

char*           read_string_from_file(const char* filename, size_t* infix_string_size);
tree*           restore_tree_by_preorder(const char* infix_string, size_t infix_string_size);

char*           remove_spaces(char* string, size_t string_size);
potential_error get_file_size(const char* filename, size_t* file_size);