#include <stdio.h>
#include <assert.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include <basetsd.h>
#include <direct.h>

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

#define PREORDER_FILENAME "preorder.txt"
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
    INIT_TYPE  = 0,

    OPERAND    = 1,
    CONSTANTA  = 2,
    VARIABLE   = 3,

    DESTR_TYPE = -1,
};

enum operation {
    INIT_OP    = 0,

    PLUS       = 1,
    MINUS      = 2,
    MUL        = 3,
    DIV        = 4,
    POW        = 5,
};

enum vars {
    X = 0,
    Y = 1,
    Z = 2,
};

typedef union {
    double    num;
    int       var;   // индекс переменной (x = 0)
    operation op;
} union_value;

typedef char TREE_DATA_TYPE;

struct tree_node {
    tree_node*      parent;      // THE_OLDEST у корня
    tree_node*      left;       
    tree_node*      right;

    node_type       type;
    union_value     value;
};

struct tree {
    tree_node*      root;        // NULL если пустое дерево

    size_t          size;        
};

potential_error initialize_tree(tree* ptr_on_tree);
potential_error destroy_tree(tree** ptr_on_tree);
potential_error destroy_node(tree* ptr_on_tree, tree_node** ptr_on_node);

tree_node*      create_num(tree* ptr_on_tree,  double    num);
tree_node*      create_var(tree* ptr_on_tree,  int       var);
tree_node*      create_op( tree* ptr_on_tree,  operation op);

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

size_t          find_node_depth(tree_node* node, size_t tree_size);
size_t          min(size_t value_1, size_t value_2);
size_t          max(size_t value_1, size_t value_2);