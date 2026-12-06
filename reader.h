#include <errno.h>
#include <stdio.h>

typedef struct {
    const char* op;
    operation   op_enum;
} op_arr;

typedef struct {
    const char* var_str;
    vars        var_enum;
} var_arr;

char*           restore_preorder(const char* filename, size_t* preorder_string_size);
void            write_preorder(tree_node* pointer_on_root, FILE* file_pointer);
tree*           restore_tree_by_preorder(const char* preorder_string, size_t preorder_string_size);

tree_node*      create_node(tree* ptr_on_tree, char* buffer);
potential_error restore_node(tree*  restored_tree, const char* preorder_string, 
                             size_t preorder_string_size, tree_node* parent, side side);
