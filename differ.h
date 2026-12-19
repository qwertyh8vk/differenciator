#define dL differ(ptr_on_tree, ptr_on_orig_root->left)
#define dR differ(ptr_on_tree, ptr_on_orig_root->right)

#define cL copy_tree(ptr_on_tree, ptr_on_orig_root->left)
#define cR copy_tree(ptr_on_tree, ptr_on_orig_root->right)

#define NUM_(a)       create_num(ptr_on_tree, a)

#define PLUS_(a, b)   make_op(ptr_on_tree,   PLUS,  a, b)
#define MINUS_(a, b)  make_op(ptr_on_tree,   MINUS, a, b)
#define MUL_(a, b)    make_op(ptr_on_tree,   MUL,   a, b)
#define DIV_(a, b)    make_op(ptr_on_tree,   DIV,   a, b)
#define POW_(a, b)    make_op(ptr_on_tree,   POW,   a, b)
#define LOG_(a, b)    make_op(ptr_on_tree,   LOG,   a, b)
#define SIN_(a, b)    make_op(ptr_on_tree,   SIN,   a, b)
#define COS_(a, b)    make_op(ptr_on_tree,   COS,   a, b)
#define TG_(a, b)     make_op(ptr_on_tree,   TG,    a, b)
#define CTG_(a, b)    make_op(ptr_on_tree,   CTG,   a, b)
#define LN_(a, b)     make_op(ptr_on_tree,   LN,    a, b)
#define EXP_(a, b)    make_op(ptr_on_tree,   EXP,   a, b)

#ifdef  ON_DEBUG
    #define CONSOLE_NODE_DUMP(...) console_node_dump(__VA_ARGS__)
    #define PRINTF(...)            printf(__VA_ARGS__)
#endif

#ifndef ON_DEBUG
    #define CONSOLE_NODE_DUMP(...)
    #define PRINTF(...)            
#endif

#define EPSILON       1e-8
#define SOLO_OP_FUNCS 0x91EBA1CEB91
#define TECHNICAL_NUM create_num(ptr_on_tree, SOLO_OP_FUNCS)

tree_node*        differ(tree* ptr_on_tree, tree_node* ptr_on_orig_root);
tree_node*        copy_tree(tree* ptr_on_tree, tree_node* ptr_on_node);
tree_node*        make_op(tree* ptr_on_tree, my_operator op, tree_node* left, tree_node* right);

potential_error   dump_dot_get_html(tree* ptr_on_tree, uint32_t* counter);

potential_error   wrap_in_number(trees_arr_struct* trees_array, double expansion_point);
tree_node*        variable_substitution(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed, double expansion_point);
tree_node*        constant_calculating(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed);

potential_error   optimize_tree(tree* ptr_on_tree);
tree_node*        optimize_node(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed);
tree_node*        constant_folding(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed);
tree_node*        neutral_rules_folding(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed);
tree_node*        child_equality_folding(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed);
bool              trees_equal(tree_node* node_a, tree_node* node_b);
bool              nodes_equal(tree_node* node_a, tree_node* node_b);

tree_node*        unary_funcs_calc(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed, 
                                   TREE_NUM_TYPE (* func)(TREE_NUM_TYPE value));

tree_node*        unary_funcs_common_part(tree* ptr_on_tree, tree_node* ptr_on_node, 
                                          TREE_NUM_TYPE to_be_optimized_val, TREE_NUM_TYPE ret_val, bool* changed);

tree_node*        binary_funcs_common_part(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed, 
                                           TREE_NUM_TYPE (* func)(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b));

TREE_NUM_TYPE     sum(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b);
TREE_NUM_TYPE     sub(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b);
TREE_NUM_TYPE     mul(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b);
TREE_NUM_TYPE     division(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b);
TREE_NUM_TYPE     power(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b);
TREE_NUM_TYPE     logariphm(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b);
TREE_NUM_TYPE     sinus(TREE_NUM_TYPE value);
TREE_NUM_TYPE     cosinus(TREE_NUM_TYPE value);
TREE_NUM_TYPE     tangens(TREE_NUM_TYPE value);
TREE_NUM_TYPE     cotangens(TREE_NUM_TYPE value);
TREE_NUM_TYPE     ln(TREE_NUM_TYPE value);
TREE_NUM_TYPE     exponent(TREE_NUM_TYPE value);

tree_node*        keep_alive(tree* ptr_on_tree, tree_node* ptr_on_node, side our_side);

tree_node*        const_zero_left(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed);
tree_node*        const_one_left(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed);
tree_node*        const_zero_right(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed);
tree_node*        const_one_right(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed);

trees_arr_struct* taylor_series(tree* ptr_on_tree, uint8_t order);
uint32_t          factorio(uint8_t i);
bool              has_variable(tree_node* node);

int               generate_taylor_script(char** strings_array, uint8_t string_array_length, double expansion_point);