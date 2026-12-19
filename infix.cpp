#include "tree.h"
#include "reader.h"
#include "differ.h"
#include "infix.h"

tree_node* full_parse(const char* infix_string, size_t ps_length) {
    sstruct s = {};

    s.index  = 0;
    s.ssize  = ps_length;
    s.string = (char *)calloc(ps_length + 1, 1);
    s.tree   = (tree *)calloc(1, sizeof(tree));

    strncpy(s.string, infix_string, ps_length);
    s.string[ps_length] = '\0';

    potential_error init_tree_st = initialize_tree(s.tree);
    PRINTF(YELLOW "init_tree_st: <%d>\n" RESET, init_tree_st);

    tree_node* root = expr(&s);
    if (root == NULL) { PRINTF("root = NULL\n"); abort(); }

    return root;
}

tree_node* expr(sstruct* s) {
    OTLADKA_PRO(YELLOW, expr);

    assert(s != NULL);
    assert(s->index < s->ssize);

    tree_node* left_node = term(s);
    assert(left_node != NULL);

    char oper = '\0';

    while (s->string[s->index] == '-' || s->string[s->index] == '+') {
        oper = s->string[s->index];

        s->index++;

        tree_node* right_node = term(s);
        assert(right_node != NULL);
        if (oper == '+') { left_node = make_op(s->tree, PLUS,  left_node, right_node); }
        else             { left_node = make_op(s->tree, MINUS, left_node, right_node); }
    }

    return left_node;
}

tree_node* term(sstruct* s) {
    // делегируем унарному БЕЗУСЛОВНО 
    OTLADKA_PRO(ORANGE, term);

    assert(s != NULL);
    assert(s->index < s->ssize);

    tree_node* left_node = unary(s);
    assert(left_node != NULL);


    char oper = '\0';

    while (s->string[s->index] == '/' || s->string[s->index] == '*') {
        oper = s->string[s->index];

        s->index++;

        tree_node* right_node = unary(s);
        assert(right_node != NULL);
        if (oper == '*') { left_node = make_op(s->tree, MUL, left_node, right_node); }
        else             { left_node = make_op(s->tree, DIV, left_node, right_node); }
    }

    return left_node;
}

tree_node* unary(sstruct* s) {
    // делегируем степени
    OTLADKA_PRO(PURPLE, unary);

    assert(s != NULL);
    assert(s->index < s->ssize);

    if (s->string[s->index] == '-') {
        s->index++; // съели -

        tree_node* unary_recurse = unary(s);
        assert(unary_recurse != NULL);

        tree_node* minus_one     = create_num(s->tree, -1);
        tree_node* negative_wrap = make_op(s->tree, MUL, unary_recurse, minus_one);
        assert(negative_wrap != NULL);
        
        return negative_wrap;
    }

    tree_node* degree_returned_us = degree(s);
    assert(degree_returned_us != NULL);

    return degree_returned_us;
}

tree_node* degree(sstruct* s) {
    // делегируем множителю (т.е. братку фактору)
    OTLADKA_PRO(BLUE, degree);

    assert(s != NULL);
    assert(s->index < s->ssize);

    tree_node* factor_returned_us = factor(s);
    assert(factor_returned_us != NULL);
    PRINTF(DARK_PURPLE "degree: factor_returned_us <%c>\n" RESET, s->string[s->index]);

    if (s->string[s->index] == '^') {
        s->index++; // съели ^

        tree_node* unary_returned_us = unary(s);
        assert(unary_returned_us != NULL);

        tree_node* degree_node = make_op(s->tree, POW, factor_returned_us, unary_returned_us);
        assert(degree_node != NULL);

        return degree_node;
    }
    
    return factor_returned_us;
}

tree_node* factor(sstruct* s) {
    // больше делегировать некому (ток вызывать expression , вот она епт рекурсия)
    
    OTLADKA_PRO(GREEN, factor);

    assert(s != NULL);
    assert(s->index < s->ssize);

    if (s->string[s->index] == '(') {
        s->index++;

        tree_node* root_of_expr = expr(s);
        assert(root_of_expr != NULL);
        assert(s->string[s->index] == ')');

        s->index++; // съели )

        return root_of_expr;
    }

    PRINTF(RED "if skipped: мы не встретили <(>\n" RESET);
    tree_node* created_node = (tree_node *)calloc(1, sizeof(tree_node));

    int offset = 0;

    find_status math_func = search_in_math_funcs(s, &created_node, &offset);
    if (math_func == FOUND) { PRINTF(RED "found in FUNCS!\n" RESET); return created_node; }

    PRINTF(BLUE "насколько мы сдвинулись по индексу " 
                "в функции search_in_math_funcs (наш offset): <%d>\n" RESET, offset);

    find_status oper = search_in_vars(s, &created_node, &offset);
    if (oper == FOUND) { PRINTF(RED "found in OPER!\n" RESET); return created_node; }

    PRINTF(BLUE "насколько мы сдвинулись по индексу " 
                "в функции search_in_vars (наш offset): <%d>\n" RESET, offset);

    search_for_num(s, &created_node);

    return created_node;
}

find_status search_in_math_funcs(sstruct* s, tree_node** node, int* offset) {
    char read_operator[MAX_FUNC_LEN + 1] = {};
    read_operator[MAX_FUNC_LEN] = '\0';

    sscanf(s->string + s->index, "%3[^^*/+-(]%n", read_operator, offset);

    for (int i = 0; i < MAX_FUNC_LEN + 1; i++) {
        PRINTF(GREEN "<%c> " RESET, read_operator[i]);
    }

    PRINTF("ПРЯМО В search_in_math_funcs: offset: <%d>\n", *offset);
    PRINTF("\n");

    for (uint8_t i = 0; i < ops_arr_size; i++) {
        if (strncmp(read_operator, operands_array[i].op_str, operands_array[i].op_str_len) == 0) {
            s->index += (size_t)*offset;

            // if(operands_array[i].is_binary) -> одна хуйня
            // if(!operands_array[i].is_binary) -> другая хуйня

            // TODO: men'she coda!

            switch (operands_array[i].op_enum) {
                case LOG:               binary_func_parse(s, node); return FOUND;
                
                case LN:   case SIN:
                case COS:  case TG:
                case CTG:  case EXP:    unary_func_parse(s, node, i); return FOUND;
    
                case PLUS: case MINUS:
                case MUL:  case DIV:
                case POW:  default:     PRINTF(RED "Необработанный случай search_in_math_funcs\n" RESET);
                                        abort();
            }
        }
    }
    
    return NOT_FOUND;
}

void binary_func_parse(sstruct* s, tree_node** node) {
    assert(s->string[s->index] == '(');
    s->index++;

    tree_node* log_exp = (tree_node *)calloc(1, sizeof(tree_node));
    log_exp = expr(s);
    assert(log_exp != NULL);

    printf(BLUE "<%c> AND <%s>\n" RESET, s->string[s->index], s->string + s->index);
    assert(s->string[s->index] == ',');
    s->index++; // схавали ,

    tree_node* log_arg = (tree_node *)calloc(1, sizeof(tree_node));
    log_arg = expr(s);
    assert(log_arg != NULL);
    assert(s->string[s->index] == ')');

    s->index++; // съели )

    *node = make_op(s->tree, LOG, log_exp, log_arg);
    assert(*node != NULL);
}

void unary_func_parse(sstruct* s, tree_node** node, uint8_t index) {
    assert(s->string[s->index] == '(');

    s->index++;
    *node = expr(s);
    assert(*node != NULL);
    assert(s->string[s->index] == ')');

    s->index++; // съели )

    *node = make_op(s->tree, operands_array[index].op_enum, *node, create_num(s->tree, SOLO_OP_FUNCS));
    assert(*node != NULL);
}

find_status search_in_vars(sstruct* s, tree_node** node, int* offset) {
    char read_var[MAX_VAR_LEN + 1] = {};
    read_var[MAX_VAR_LEN] = '\0';

    sscanf(s->string + s->index, "%2[^^*/+-(]%n", read_var, offset);
    for (int i = 0; i < MAX_VAR_LEN + 1; i++) {
        PRINTF(PURPLE "<%c> " RESET, read_var[i]);
    }
    PRINTF("\n");

    PRINTF("ПРЯМО В search_in_vars: offset: <%d>\n", *offset);

    for (uint8_t i = 0; i < vars_arr_size; i++) {
        if (strncmp(read_var, vars_array[i].var_str, vars_array[i].var_str_len) == 0) {
            *node = create_var(s->tree, vars_array[i].var_enum);
            assert(*node != NULL);
            s->index++;

            return FOUND;
        }
    }
    
    return NOT_FOUND;
} 

void search_for_num(sstruct* s, tree_node** node) {
    char*  end_ptr = (char *)0xBADBEEF;
    TREE_NUM_TYPE num = strtod(s->string + s->index, &end_ptr);

    assert(!(fabs(num - 0) < EPSILON && end_ptr == (char *)0xBADBEEF));

    *node = create_num(s->tree, num);
    assert(*node != NULL);

    PRINTF("endptr: <%s> && s->string: <%s>\n", end_ptr, s->string + s->index);
    PRINTF("skipped amount: <%zu>\n", (size_t)(end_ptr - (s->string + s->index)));
    s->index += (size_t)(end_ptr - (s->string + s->index)); // съели число
}
