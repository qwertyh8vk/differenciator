#include <assert.h>
#include <ctype.h>
#include <fcntl.h>
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define TAYLOR_ACCURACY 5

// #define ON_DEBUG

#define MAX_SVG_NAMESIZE            128
#define TERMINAL_MAX_LINE           512

#ifndef MAX_CARD_LEN
    #define MAX_CARD_LENGTH 64
#endif

#define THE_OLDEST (tree_node *)    0x91D01BAEB
#define POISON_TREE (tree *)        0x04E101337

#define VALUE_INITIAL               1337
#define VALUE_DESTROYED             1488

#define POISON_NODE  (tree_node *)  0xBADBEEF

#define INFIX_FILENAME    "infix.txt"
#define HTML_FILENAME     "tree_dump.html"
#define CSS_FILENAME      "tree_dump.css"
#define DOT_FILENAME      "tree_dump.dot"
#define LOG_DIRNAME       "tree_logs"

#define RED               "\033[1;31m"
#define GREEN             "\033[1;32m"
#define YELLOW            "\033[1;33m"
#define BLUE              "\033[1;34m"
#define PURPLE            "\033[1;35m"
#define DARK_PURPLE       "\033[38;2;85;26;139m"
#define ORANGE            "\033[38;5;208m"
#define RESET             "\033[0m"

typedef double TREE_NUM_TYPE;

enum potential_error  {
    OK                     = 0,
    REALLOC_FAILED         = 1,
    CALLOC_FAILED          = 2,
    UNCONNECTED_NODE       = 3,
    SPOILED_NODE           = 4,
    LEFT_EQ_RIGHT          = 5,
    LEFT_BUSY              = 6,
    RIGHT_BUSY             = 7,
    RING_DETECTED          = 8,
    ITS_A_ROOT             = 9,
    ALREADY_HAS_PARENT     = 10,
    CONNECT_FIRST_THEN_ADD = 11,
    WHAT_THE_SIDE          = 12,
    NERAZBERIHA            = 13,
    ITS_NOT_A_LEAF         = 14,
    FILE_NOT_OPENNED       = 15,
    STAT_ERR               = 16,
    CREATE_NODE_ERR        = 17,
    SCANF_ERR              = 18,
    INCORR_INPUT           = 19,
    BUILD_SVG_ERR          = 20,
    INCORR_NODE_TYPE       = 21,
    INCORR_COL_FCOL        = 22,
}; 

enum side {
    LEFT  = -1,
    RIGHT =  1,
};

enum node_type {
    OPERATOR   = 0,
    CONSTANTA  = 1,
    VARIABLE   = 2,

    INIT_TYPE  = 100,
    DESTR_TYPE = -1,
};

enum my_operator : uint8_t {
    PLUS       = 0,
    MINUS      = 1,
    MUL        = 2,
    DIV        = 3,
    POW        = 4,
    LOG        = 5,
    SIN        = 6, 
    COS        = 7,
    TG         = 8,
    CTG        = 9,
    LN         = 10,
    EXP        = 11,
};

enum vars : uint8_t {
    X = 0,
    Y = 1,
    Z = 2,
};

enum destination {
    GNU   = 0,
    LATEX = 1,
};

typedef struct {
    node_type   node_type_enum;
    const char* node_type_string;
} node_type_struct;

typedef union {
    TREE_NUM_TYPE num;
    const char*   ptr_on_string;
} union_value;

typedef union {
    vars        var_enum;
    my_operator op_enum;
} union_enum;

struct tree_node {
    tree_node*       parent; 
    tree_node*       left;       
    tree_node*       right;

    node_type_struct nt_struct;
    union_value      value;
    union_enum       node_enum;
};

struct tree {
    tree_node*      root;        
    size_t          size;        
};

struct trees_arr_struct {
    tree*   trees_arr;
    uint8_t capacity;
    uint8_t size;
};

extern node_type_struct node_enum_string_table;

potential_error initialize_tree(tree* ptr_on_tree);
void            destroy_node(tree* ptr_on_tree, tree_node* ptr_on_node);

tree_node*      create_num(tree* ptr_on_tree, TREE_NUM_TYPE num);
tree_node*      create_var(tree* ptr_on_tree, vars var);
tree_node*      create_op(tree* ptr_on_tree, my_operator op);

tree_node*      create_common_part(tree* ptr_on_tree);

potential_error node_fprintf(FILE* file_pointer, tree_node* ptr_on_node, const char* color, const char* fill_color);

potential_error connect_node(tree_node* ptr_on_parent, tree_node* node_to_connect, side side);

potential_error check_parent(tree_node* ptr_on_parrent, side side);
potential_error check_tobelinked_node(tree_node* node_to_connect);

potential_error dump_node(tree_node* ptr_on_node, FILE* file_pointer);
potential_error dump_tree(tree* ptr_on_tree, const char* filename);

int             build_svg(const char* dot_file, char* svg_name);
potential_error make_html(const char* filename, const char* svg_path, const char* svg_name);

potential_error find_mutual_path(tree_node* first_node, tree_node* second_node, size_t tree_size);
potential_error find_diff_path();

void            console_node_dump(tree_node* node);
void            align_nodes(tree_node** first_node,   tree_node** second_node, 
                            size_t*     first_depth,  size_t*     second_depth);

potential_error no_color_fprintf(tree_node* ptr_on_node, FILE* file_pointer);
potential_error color_fprintf(tree_node* ptr_on_node, FILE* file_pointer, 
                              const char* color, const char* fill_color);

size_t          find_node_depth(tree_node* node, size_t tree_size);
size_t          min(size_t value_1, size_t value_2);
size_t          max(size_t value_1, size_t value_2);