
#include "tree.h"
#include "reader.h"
#include "differ.h"

int main() {
    size_t preorder_string_size = 0;

    const char* preorder_string = restore_preorder(PREORDER_FILENAME, &preorder_string_size);
    if (preorder_string == NULL) { return -1; }

    printf(RED "preorder_string: <%s>\n" RESET, preorder_string);

    tree* restored_equation = restore_tree_by_preorder(preorder_string, preorder_string_size);
    printf(GREEN "restored_tree: <%p>\n\n" RESET, restored_equation);

    potential_error dump_tree_status = dump_tree(restored_equation, DOT_FILENAME);
    printf(YELLOW "dump tree status: <%d>\n" RESET, dump_tree_status);

    char svg_name[MAX_SVG_NAMESIZE] = {};
    int build_svg_status = build_svg(DOT_FILENAME, svg_name);
    if (build_svg_status != 0) { return build_svg_status; }

    potential_error make_html_status = make_html(HTML_FILENAME, LOG_DIRNAME, svg_name);
    printf(YELLOW "dump html status: <%d>\n" RESET, make_html_status);

    tree* diffed_tree = (tree* )calloc(1, sizeof(diffed_tree));
    tree_node* root_of_diffed = differ(diffed_tree, restored_equation->root);
    diffed_tree->root = root_of_diffed;

    printf("а сюда попадаем?\n");

    potential_error dump_tree_2_status = dump_tree(diffed_tree, DOT_FILENAME);
    printf(YELLOW "dump tree status: <%d>\n" RESET, dump_tree_2_status);

    char svg_2_name[MAX_SVG_NAMESIZE] = {};
    int build_svg_2_status = build_svg(DOT_FILENAME, svg_2_name);
    if (build_svg_2_status != 0) { return build_svg_2_status; }

    potential_error make_html_2_status = make_html(HTML_FILENAME, LOG_DIRNAME, svg_2_name);
    printf(YELLOW "dump html status: <%d>\n" RESET, make_html_2_status);

    return 0;
}

tree_node* make_op(tree* ptr_on_tree, operation op, tree_node* left, tree_node* right) {
    assert(left  != NULL);
    assert(right != NULL);

    tree_node* node = create_op(ptr_on_tree, op);
    assert(node);

    if (connect_node(node, left,  LEFT)  != OK) { printf(RED "connect LEFT failed\n" RESET);  abort(); }
    if (connect_node(node, right, RIGHT) != OK) { printf(RED "connect RIGHT failed\n" RESET); abort(); }

    return node;
}

// функция должна вернуть корень нового дерева
tree_node* differ(tree* ptr_on_tree, tree_node* ptr_on_orig_root) {
    assert(ptr_on_tree != NULL && ptr_on_orig_root != NULL);

    node_type nt = ptr_on_orig_root->type;
    switch (nt) {
        case OPERAND: {
            operation op = ptr_on_orig_root->value.op;

            switch (op) {
                case PLUS: {
                    tree_node* plus_node = PLUS_(dL, dR);

                    return plus_node;
                }

                case MINUS: {
                    tree_node* minus_node = MINUS_(dL, dR);

                    return minus_node;
                }

                case MUL: {
                    tree_node* mul_left  = MUL_(dL, cR);
                    tree_node* mul_right = MUL_(cL, dR);
                    tree_node* main_plus = PLUS_(mul_left, mul_right);

                    return main_plus;
                }
            
                case DIV: {
                    tree_node* mul_left   = MUL_(dL, cR);
                    tree_node* mul_right  = MUL_(cL, dR);
                    tree_node* main_minus = MINUS_(mul_left, mul_right);
                    tree_node* g_pow_2    = MUL_(cR, cR);
                    tree_node* main_div   = DIV_(main_minus, g_pow_2);

                    return main_div;
                }

                case POW: {
                    tree_node* const_one   = create_num(ptr_on_tree, 1);
                    tree_node* n_without_1 = MINUS_(cR, const_one);
                    tree_node* x_pow       = POW_(cL, n_without_1);
                    tree_node* main_mul    = MUL_(cR, x_pow);

                    // "n * x ^ n - 1"
                    // "f^g -> e^(g*lnf)"

                    return main_mul;
                }


                default:
                    printf(RED "ABORTING\n" RESET);
                    abort();
            }
        } 

        case VARIABLE: {
           tree_node* var_node = create_num(ptr_on_tree, 1);
           return var_node;
        }

        case CONSTANTA: {
           tree_node* const_node = create_num(ptr_on_tree, 0);
           return const_node;
        }

        default:
            printf(RED "ABORTING\n" RESET);
            abort();
    }
}

tree_node* copy_tree(tree* ptr_on_tree, tree_node* ptr_on_node) {
    if (ptr_on_node == NULL) { return NULL; }

    tree_node* node = (tree_node *)calloc(1, sizeof(tree_node));

    node->type = ptr_on_node->type;
    switch (ptr_on_node->type) {
        case OPERAND:
            node->value.op = ptr_on_node->value.op;
            break;

        case VARIABLE:
            node->value.var = ptr_on_node->value.var;
            break;

        case CONSTANTA:
            node->value.num = ptr_on_node->value.num;
            break;

        default:
            printf(RED "ABORTING\n" RESET);
            abort();
    }

    tree_node* left_kid  = copy_tree(ptr_on_tree, ptr_on_node->left);
    tree_node* right_kid = copy_tree(ptr_on_tree, ptr_on_node->right);

    if (left_kid != NULL)  { 
        potential_error connect_left_err = connect_node(node, left_kid, LEFT);
        if (connect_left_err != OK) { printf(RED "ABORTING\n" RESET); abort(); }    
    }   
    
    if (right_kid != NULL) { 
        potential_error connect_right_err = connect_node(node, right_kid, RIGHT); 
        if (connect_right_err != OK) { printf(RED "ABORTING\n" RESET); abort(); }    
    }

    return node;
}