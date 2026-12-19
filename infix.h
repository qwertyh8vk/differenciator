#include <math.h>

#define  MAX_FUNC_LEN 3
#define  MAX_VAR_LEN  2

#ifdef   ON_DEBUG                                                                                
    #define  OTLADKA_PRO(COLOR, func)                                                                \
        static int e = 1;                                                                            \
        for (int i = 0; i < e * 8; i++) {                                                            \
            printf(COLOR "-");                                                                       \
        }                                                                                            \
        printf("> " #func " итерация: %d\n", e);                                                     \
        printf(#func " index state: <%c>, <%s>\n" RESET, s->string[s->index], s->string + s->index); \
        getchar();                                                                                   \
        e++;                                                                                         
#endif

#ifndef  ON_DEBUG
    #define  OTLADKA_PRO(COLOR, func) 
#endif

typedef struct {
    char*   string;
    size_t  index;
    size_t  ssize;
    tree*   tree;
} sstruct;

enum find_status {
    NOT_FOUND = 0,
    FOUND     = 1,
};

tree_node*  full_parse(const char* infix_string, size_t ps_length);

tree_node*  expr(sstruct* s);
tree_node*  term(sstruct* s);
tree_node*  unary(sstruct* s);
tree_node*  degree(sstruct* s);
tree_node*  factor(sstruct* s);

find_status search_in_math_funcs(sstruct* s, tree_node** node, int* offset);
find_status search_in_vars(sstruct* s, tree_node** node, int* offset);

void        search_for_num(sstruct* s, tree_node** node);
void        binary_func_parse(sstruct* s, tree_node** node);
void        unary_func_parse(sstruct* s, tree_node** node, uint8_t index);