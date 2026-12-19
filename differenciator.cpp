// TODO - split log и f(x)^g(x)
// TODO - тейлор
// TODO - оптимизатор
// TODO - запись рекурсивным спуском

#include "tree.h"
#include "reader.h"
#include "differ.h"
#include "latex_dump.h"
#include <math.h>
#include <time.h>

// #define SPEED_MODE

#ifdef SPEED_MODE
    #define GEN_LATEX(...) 
#endif

#ifndef SPEED_MODE
    #define GEN_LATEX(...) gen_latex(__VA_ARGS__)
#endif

int main() {
    size_t infix_string_size = 0;
    uint32_t dump_counter = 0;

    const char* infix_string_ns = remove_spaces(read_string_from_file(INFIX_FILENAME, 
                                                &infix_string_size), 
                                                infix_string_size);

    if (infix_string_ns == NULL) { return -1; }
    printf(RED "infix_string: <%s>\n" RESET, infix_string_ns);

    tree* restored_equation = restore_tree_by_preorder(infix_string_ns, infix_string_size);
    printf(GREEN "restored_tree: <%p>\n\n" RESET, restored_equation);

    trees_arr_struct* taylor = taylor_series(restored_equation, TAYLOR_ACCURACY);

    for (uint8_t i = 0; i < taylor->size - 3; i++) 
    { dump_dot_get_html(&(taylor->trees_arr[i]), &dump_counter); }

    potential_error dl_status = gnu_latex_dump("latex.txt", taylor, LATEX);
    printf(BLUE "MEOW: <%d>\n\n" RESET, dl_status);

    // --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- --- //

    GEN_LATEX("differenciator.tex", "latex.txt", 2);

    double exp_point = 1.0;
    // wrap_in_number(taylor, exp_point);
    gnu_latex_dump("gnu.txt", taylor, GNU);

    char** ptr_on_derivs = (char **)calloc(taylor->size, sizeof(char *));
    fill_ptr_on_derivs_arr(ptr_on_derivs, "gnu.txt", taylor->size);
    printf(PURPLE "размер Тейлора: <%hhu>\n" RESET, taylor->size);

    return generate_taylor_script(ptr_on_derivs, taylor->size, exp_point);
}

int generate_taylor_script(char** strings_array, uint8_t string_array_length, double expansion_point) {   
    mkdir("gnu_graphics", 0755);

    FILE* script_file = fopen("gnu_graphics/plot.gp", "w");
    if (script_file == NULL) { printf(RED "gen_gnuplot: file not openned\n" RESET); return -1; }

    fprintf(script_file, "set terminal png size 1440, 1080\n");
    fprintf(script_file, "set output 'gnu_graphics/func_graph.png'\n");
    fprintf(script_file, "set xrange [0.3:2.5]\n");
    fprintf(script_file, "set yrange [0:5]\n");
    fprintf(script_file, "set samples 2400\n");
    fprintf(script_file, "set grid\n");
    fprintf(script_file, "a = %lf\n", expansion_point);

    for (size_t order = 0; order < string_array_length; order++) {
        fprintf(script_file, "f%zu(x) = %s\n", order, strings_array[order]);
    }

    fprintf(script_file, "taylor(x) = ");

    for (size_t order = 0; order < string_array_length; order++) {
        const char* separator = "BLUDODNYA";

        if (order == 0) { separator = "";    }
        else            { separator = " + "; }

        fprintf(script_file, "%sf%zu(a)*(x-a)**%zu", separator, order, order);
    }

    fprintf(script_file, "\ntangent(x) = f0(a) + f1(a)*(x-a)\n");
    fprintf(script_file, "set label "" at %lf, tangent(%lf) point pt 6 ps 1.75 lc rgb \"red\"\n", expansion_point, expansion_point);
    fprintf(script_file, "plot f0(x) title 'f(x)', taylor(x) title 'Taylor', tangent(x) title 'KasalO4KA'\n");
    fclose(script_file);

    return system("gnuplot gnu_graphics/plot.gp");
}

tree_node* make_op(tree* ptr_on_tree, my_operator op, tree_node* left, tree_node* right) {
    PRINTF(RED "OP'ка которую мы получили: <%d>\n" RESET, op);    

    assert(ptr_on_tree != NULL);
    assert(left        != NULL);
    assert(right       != NULL); 

    potential_error err = OK;

    tree_node* node = create_op(ptr_on_tree, op);
    assert(node);

    if ((err = connect_node(node, left,  LEFT))  != OK) { printf(RED "err <%d> connect LEFT failed\n" RESET, err);  abort(); }
    if ((err = connect_node(node, right, RIGHT)) != OK) { printf(RED "err <%d> connect RIGHT failed\n" RESET, err); abort(); }

    return node;
}

tree_node* differ(tree* ptr_on_tree, tree_node* ptr_on_orig_root) {
    PRINTF(DARK_PURPLE "ptr_on_orig_root: <%p>\n" RESET, ptr_on_orig_root);

    assert(ptr_on_tree      != NULL);
    assert(ptr_on_orig_root != NULL);

    node_type nt = ptr_on_orig_root->nt_struct.node_type_enum;
    switch (nt) {
        case OPERATOR: {
            my_operator op_enum = ptr_on_orig_root->node_enum.op_enum;

            switch (op_enum) {
                case PLUS:  return PLUS_(dL, dR);
                case MINUS: return MINUS_(dL, dR);
                case MUL:   return PLUS_(MUL_(dL, cR), MUL_(cL, dR));
                case DIV:   return DIV_(MINUS_(MUL_(dL, cR), MUL_(cL, dR)), MUL_(cR, cR));

                case POW: {
                    bool f_var = has_variable(ptr_on_orig_root->left);
                    bool g_var = has_variable(ptr_on_orig_root->right);

                    if      (f_var == false && g_var == false) return NUM_(0);
                    else if (f_var == false && g_var == true)  return MUL_(MUL_(POW_(cL, cR), LN_(cL, TECHNICAL_NUM)), dL);
                    else if (f_var == true && g_var == false)  return MUL_(MUL_(cR, POW_(cL, MINUS_(cR, NUM_(1)))), dL);

                    else return MUL_(POW_(cL, cR), PLUS_(MUL_(dR, LN_(cL, TECHNICAL_NUM)), DIV_(MUL_(cR, dL), cL)));
                }

                case LOG: {
                    bool f_var = has_variable(ptr_on_orig_root->left);
                    bool g_var = has_variable(ptr_on_orig_root->right);

                    if      (f_var == false && g_var == false) return NUM_(0);
                    else if (f_var == false && g_var == true)  return DIV_(dR, MUL_(cR, LN_(cL, TECHNICAL_NUM)));   
                    else if (f_var == true && g_var == false)  return MUL_(DIV_(MUL_(dL, LN_(cR, TECHNICAL_NUM)), 
                                                                           MUL_(cL, POW_(LN_(cL, TECHNICAL_NUM), NUM_(2)))), NUM_(-1));
                    
                    else return DIV_(MINUS_(MUL_(DIV_(dR, cR), LN_(cL, TECHNICAL_NUM)), 
                                     MUL_(DIV_(dL, cL), LN_(cR, TECHNICAL_NUM))), POW_(LN_(cL, TECHNICAL_NUM), NUM_(2)));
                }

                case SIN: return MUL_(COS_(cL, TECHNICAL_NUM), dL);
                case COS: return MUL_(MUL_(SIN_(cL, TECHNICAL_NUM), dL), NUM_(-1));
                case TG:  return DIV_(dL, POW_(COS_(cL, TECHNICAL_NUM), NUM_(2)));
                case CTG: return MUL_(DIV_(dL, POW_(SIN_(cL, TECHNICAL_NUM), NUM_(2))), NUM_(-1));
                case LN:  return DIV_(dL, cL);
                case EXP: return MUL_(EXP_(cL, TECHNICAL_NUM), dL);

                default:
                    printf(RED "ABORTING\n" RESET);
                    abort();
            }
        } 

        case VARIABLE:  return NUM_(1);

        case CONSTANTA: return NUM_(0);

        case INIT_TYPE:
        case DESTR_TYPE:
        default:
            printf(RED "branch init_type | destr_type | default: ABORTING\n" RESET);
            abort();
    }
}

tree_node* copy_tree(tree* ptr_on_tree, tree_node* ptr_on_node) {
    if (ptr_on_node == NULL) { return NULL; }

    tree_node* node = (tree_node *)calloc(1, sizeof(tree_node));
    node_type nt = ptr_on_node->nt_struct.node_type_enum;

    node->nt_struct.node_type_enum = nt;
    switch (nt) {
        case OPERATOR: 
            node->nt_struct.node_type_string = "OPERATOR";
            node->value.ptr_on_string = ptr_on_node->value.ptr_on_string;

            node->node_enum.op_enum = ptr_on_node->node_enum.op_enum;

            break;

        case VARIABLE:
            node->nt_struct.node_type_string = "VARIABLE";
            node->value.ptr_on_string = ptr_on_node->value.ptr_on_string;

            break;

        case CONSTANTA:
            node->nt_struct.node_type_string = "CONSTANTA";
            node->value.num = ptr_on_node->value.num;

            break;

        case INIT_TYPE:
        case DESTR_TYPE:
        default:
            printf(RED "ABORTING\n" RESET);
            abort();
    }

    ptr_on_tree->size += 1;

    tree_node* left_kid  = copy_tree(ptr_on_tree, ptr_on_node->left);
    tree_node* right_kid = copy_tree(ptr_on_tree, ptr_on_node->right);

    if (left_kid != NULL)  { 
        potential_error connect_left_err = connect_node(node, left_kid, LEFT);
        if (connect_left_err != OK) { printf(RED "connect_left_err, ABORTING\n" RESET); abort(); }    
    }   
    
    if (right_kid != NULL) { 
        potential_error connect_right_err = connect_node(node, right_kid, RIGHT); 
        if (connect_right_err != OK) { printf(RED "connect_right_err, ABORTING\n" RESET); abort(); }    
    }

    return node;
}

potential_error dump_dot_get_html(tree* ptr_on_tree, uint32_t* counter) {
    potential_error dump_tree_status = dump_tree(ptr_on_tree, DOT_FILENAME);
    printf(YELLOW "dump_tree_<%u> status: <%d>\n" RESET, *counter, dump_tree_status);

    *counter += 1;

    char svg_name[MAX_SVG_NAMESIZE] = {};
    int build_svg_status = build_svg(DOT_FILENAME, svg_name);
    if (build_svg_status != 0) { return BUILD_SVG_ERR; }
    potential_error make_html_status = make_html(HTML_FILENAME, LOG_DIRNAME, svg_name);
    printf(YELLOW "dump html status: <%d>\n" RESET, make_html_status);

    return make_html_status;
}

potential_error wrap_in_number(trees_arr_struct* trees_array, double expansion_point) {
    for (uint8_t i = 2; i < trees_array->size; i++) {
        tree* ptr_on_tree = &(trees_array->trees_arr[i]);
        assert(ptr_on_tree != NULL);

        bool changed = false;
        do {
            changed = false;
            ptr_on_tree->root = variable_substitution(ptr_on_tree, ptr_on_tree->root, &changed, expansion_point);
            ptr_on_tree->root->parent = THE_OLDEST;
        } while (changed);
    }

    return OK;
}

tree_node* variable_substitution(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed, double expansion_point) {
    assert(ptr_on_node != NULL);

    if (ptr_on_node->nt_struct.node_type_enum == OPERATOR) { 
        ptr_on_node->left = variable_substitution(ptr_on_tree, ptr_on_node->left, changed, expansion_point); 
        ptr_on_node->left->parent = ptr_on_node;

        ptr_on_node->right = variable_substitution(ptr_on_tree, ptr_on_node->right, changed, expansion_point);
        ptr_on_node->right->parent = ptr_on_node;

        return constant_calculating(ptr_on_tree, ptr_on_node, changed);
    }

    else if (ptr_on_node->nt_struct.node_type_enum == CONSTANTA) { return ptr_on_node; }

    else if (ptr_on_node->nt_struct.node_type_enum == VARIABLE)  {         
        tree_node* constanta = create_num(ptr_on_tree, expansion_point);
        PRINTF("destroy node #variable_substitution\n");                    
        destroy_node(ptr_on_tree, ptr_on_node);
        *changed = true;

        return constanta;  
    }

    else { printf(RED "Да, аборты это грех, но variable_substitution попал именно сюда\n" RESET); abort(); }
}

tree_node* constant_calculating(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed) {
    assert(ptr_on_tree != NULL && ptr_on_node != NULL);

    switch (ptr_on_node->node_enum.op_enum) {
        case PLUS:  return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, sum);
        case MINUS: return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, sub);
        case MUL:   return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, mul);
        case DIV:   return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, division);
        case POW:   return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, power);
        case LOG:   return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, logariphm);

        case SIN:   return unary_funcs_calc(ptr_on_tree, ptr_on_node, changed, sinus);    
        case COS:   return unary_funcs_calc(ptr_on_tree, ptr_on_node, changed, cosinus);   
        case TG:    return unary_funcs_calc(ptr_on_tree, ptr_on_node, changed, tangens);    
        case CTG:   return unary_funcs_calc(ptr_on_tree, ptr_on_node, changed, cotangens);
        case LN:    return unary_funcs_calc(ptr_on_tree, ptr_on_node, changed, ln);    
        case EXP:   return unary_funcs_calc(ptr_on_tree, ptr_on_node, changed, exponent);

        default:
                    printf(RED "constant_folding: branch default\n" RESET);
                    abort();
    }
}

tree_node* unary_funcs_calc(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed, 
                            TREE_NUM_TYPE (* func)(TREE_NUM_TYPE value)) 
{
    assert(fabs(ptr_on_node->right->value.num - SOLO_OP_FUNCS) < EPSILON);        

    // printf(RED "пишет unary_funcs_calc с гетчаром: что выдаст функция: <%lf>\n", func(ptr_on_node->left->value.num));
    // getchar();

    tree_node* constanta = create_num(ptr_on_tree, func(ptr_on_node->left->value.num));
    PRINTF("destroy node #unary_funcs_calc\n");                    
    destroy_node(ptr_on_tree, ptr_on_node);
    *changed = true;

    return constanta;                                                        
}

potential_error optimize_tree(tree* ptr_on_tree) {
    assert(ptr_on_tree != NULL);
    bool changed = false;
    do {
        changed = false;
        ptr_on_tree->root = optimize_node(ptr_on_tree, ptr_on_tree->root, &changed);
        ptr_on_tree->root->parent = THE_OLDEST;
    } while (changed);

    return OK;
}

tree_node* optimize_node(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed) {
    assert(ptr_on_node != NULL);

    if (ptr_on_node->nt_struct.node_type_enum == OPERATOR) 
    { 
        ptr_on_node->left = optimize_node(ptr_on_tree, ptr_on_node->left, changed); 
        ptr_on_node->left->parent = ptr_on_node;

        ptr_on_node->right = optimize_node(ptr_on_tree, ptr_on_node->right, changed);
        ptr_on_node->right->parent = ptr_on_node;

        tree_node* opt_node = constant_folding(ptr_on_tree, ptr_on_node, changed);
        if (opt_node != ptr_on_node) { *changed = true; return opt_node; }

        opt_node = neutral_rules_folding(ptr_on_tree, ptr_on_node, changed);
        if (opt_node != ptr_on_node) { *changed = true; return opt_node; }

        return child_equality_folding(ptr_on_tree, ptr_on_node, changed);
    }

    else if (ptr_on_node->nt_struct.node_type_enum == VARIABLE 
          || ptr_on_node->nt_struct.node_type_enum == CONSTANTA) { return ptr_on_node; }

    else { printf(RED "Да, аборты это грех, но optimize_node попал именно сюда\n" RESET); abort(); }
}

tree_node* constant_folding(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed) {
    assert(ptr_on_tree != NULL && ptr_on_node != NULL);

    CONSOLE_NODE_DUMP(ptr_on_node);
    CONSOLE_NODE_DUMP(ptr_on_node->left);
    CONSOLE_NODE_DUMP(ptr_on_node->right);

    if (ptr_on_node->left->nt_struct.node_type_enum  == CONSTANTA
    &&  ptr_on_node->right->nt_struct.node_type_enum == CONSTANTA) 
    {
        switch (ptr_on_node->node_enum.op_enum) {
            case PLUS:  return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, sum);
            case MINUS: return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, sub);
            case MUL:   return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, mul);
            case DIV:   return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, division);
            case POW:   return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, power);
            case LOG:   return binary_funcs_common_part(ptr_on_tree, ptr_on_node, changed, logariphm);

            // -|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|

            case SIN:   return unary_funcs_common_part(ptr_on_tree, ptr_on_node, 0, 0, changed);    
            case COS:   return unary_funcs_common_part(ptr_on_tree, ptr_on_node, 0, 1, changed);   
            case TG:    return unary_funcs_common_part(ptr_on_tree, ptr_on_node, 0, 0, changed);    

            case CTG:   assert(fabs(ptr_on_node->left->value.num - 0) > EPSILON);
                        assert(fabs(ptr_on_node->right->value.num - SOLO_OP_FUNCS) < EPSILON);

                        *changed = false; 
                        return ptr_on_node;

            case LN:    return unary_funcs_common_part(ptr_on_tree, ptr_on_node, 1, 0, changed);     

            case EXP:   return unary_funcs_common_part(ptr_on_tree, ptr_on_node, 0, 1, changed);  

            default:
                        printf(RED "constant_folding: branch default\n" RESET);
                        abort();
        }
    }

    else { return ptr_on_node; } // ничего не меняем 
}

tree_node* neutral_rules_folding(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed) {
    assert(ptr_on_tree != NULL && ptr_on_node != NULL);

    if (ptr_on_node->left->nt_struct.node_type_enum == CONSTANTA) {
        if (fabs(ptr_on_node->left->value.num - 0) < EPSILON)     { return const_zero_left(ptr_on_tree, ptr_on_node, changed); }
        else if(fabs(ptr_on_node->left->value.num - 1) < EPSILON) { return const_one_left(ptr_on_tree, ptr_on_node, changed); }
        else                                                      { *changed = false; return ptr_on_node; }
    }

    else if (ptr_on_node->right->nt_struct.node_type_enum == CONSTANTA) {
        if (fabs(ptr_on_node->right->value.num - 0) < EPSILON)     { return const_zero_right(ptr_on_tree, ptr_on_node, changed); }
        else if(fabs(ptr_on_node->right->value.num - 1) < EPSILON) { return const_one_right(ptr_on_tree, ptr_on_node, changed); }
        else                                                       { *changed = false; return ptr_on_node;}
    }
    
    return ptr_on_node;
}

tree_node* binary_funcs_common_part(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed, 
                                    TREE_NUM_TYPE (* func)(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b)) 
{
    assert(ptr_on_tree != NULL && ptr_on_node != NULL);     

    TREE_NUM_TYPE num = func((ptr_on_node->left)->value.num, (ptr_on_node->right)->value.num); 
    tree_node* constanta = create_num(ptr_on_tree, num); 

    PRINTF("destroy node #1\n");                                           
    destroy_node(ptr_on_tree, ptr_on_node); 

    *changed = true;                                                                                    
    return constanta;   
}

tree_node* child_equality_folding(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed) { 
    assert(ptr_on_tree != NULL && ptr_on_node != NULL);

    if (trees_equal(ptr_on_node->left, ptr_on_node->right)) {
        *changed = true;

        switch (ptr_on_node->node_enum.op_enum) {
            case PLUS: {
                tree_node* left_kid = keep_alive(ptr_on_tree, ptr_on_node, LEFT);
                assert(left_kid != NULL);
                tree_node* res = MUL_(left_kid, create_num(ptr_on_tree, 2));

                return res;
            }

            case MINUS: {
                destroy_node(ptr_on_tree, ptr_on_node);

                return create_num(ptr_on_tree, 0);
            }

            case MUL: {
                tree_node* left_kid = keep_alive(ptr_on_tree, ptr_on_node, LEFT);
                assert(left_kid != NULL);
                tree_node* res = POW_(left_kid, create_num(ptr_on_tree, 2));

                return res;
            }

            case DIV: {
                destroy_node(ptr_on_tree, ptr_on_node);

                return create_num(ptr_on_tree, 1);
            }

            default:    
                break;
        }
    }

    *changed = false;
    return ptr_on_node;
}

bool trees_equal(tree_node* node_a, tree_node* node_b) {
    if (node_a == NULL && node_b == NULL) return true;   // оба пусты
    if (node_a == NULL || node_b == NULL) return false;  // структура разная

    bool nodes_equal_st = nodes_equal(node_a, node_b);

    if (nodes_equal_st != 1)              return false;

    return trees_equal(node_a->left,  node_b->left) &&
           trees_equal(node_a->right, node_b->right);
}

bool nodes_equal(tree_node* node_a, tree_node* node_b) {
    if (node_a->nt_struct.node_type_enum != node_b->nt_struct.node_type_enum) return false;
    
    switch (node_a->nt_struct.node_type_enum) {
        case OPERATOR:
            if (node_a->node_enum.op_enum != node_b->node_enum.op_enum) return false;
            break;

        case CONSTANTA:
            if (fabs(node_a->value.num - node_b->value.num) > EPSILON) return false;
            break;

        case VARIABLE:
            if (node_a->node_enum.var_enum != node_b->node_enum.var_enum) return false;
            break;

        default:
            printf("nodes equal - branch default\n"); 
            abort(); 
    }

    return true;
}

// -|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|

TREE_NUM_TYPE sum(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b) {
    return value_a + value_b;
}

TREE_NUM_TYPE sub(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b) {
    return value_a - value_b;
}

TREE_NUM_TYPE mul(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b) {
    return value_a * value_b;
}

TREE_NUM_TYPE division(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b) {
    assert(fabs(value_b - 0) > EPSILON);
    return value_a / value_b;
}

TREE_NUM_TYPE power(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b) {
    return pow(value_a, value_b);
}

TREE_NUM_TYPE logariphm(TREE_NUM_TYPE value_a, TREE_NUM_TYPE value_b) {
    assert(value_a > 0 && (fabs(value_a - 1) > EPSILON));
    assert(value_b > 0);

    return log(value_b) / log(value_a);
}

TREE_NUM_TYPE sinus(TREE_NUM_TYPE value) {
    return sin(value);
}

TREE_NUM_TYPE cosinus(TREE_NUM_TYPE value) {
    return cos(value);
}

TREE_NUM_TYPE tangens(TREE_NUM_TYPE value) {
    return tan(value);
}

TREE_NUM_TYPE cotangens(TREE_NUM_TYPE value) {
    assert(fabs(value - 0) > EPSILON);

    return (cos(value) / sin(value));
}

TREE_NUM_TYPE ln(TREE_NUM_TYPE value) {
    assert(value > 0);

    return log(value);
}

TREE_NUM_TYPE exponent(TREE_NUM_TYPE value) {
    return exp(value);
}

// -|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|-|

tree_node* unary_funcs_common_part(tree* ptr_on_tree, tree_node* ptr_on_node, 
                                   TREE_NUM_TYPE to_be_optimized_val, TREE_NUM_TYPE ret_val, bool* changed) 
{
    assert(fabs(ptr_on_node->right->value.num - SOLO_OP_FUNCS) < EPSILON);        

    if (fabs(ptr_on_node->left->value.num - to_be_optimized_val) < EPSILON) {    
        tree_node* constanta = create_num(ptr_on_tree, ret_val);
        PRINTF("destroy node #2\n");                    
        destroy_node(ptr_on_tree, ptr_on_node);
        *changed = true;

        return constanta;                                                        
    }                                                                  

    *changed = false;

    return ptr_on_node;
}

tree_node* keep_alive(tree* ptr_on_tree, tree_node* ptr_on_node, side our_side) {
    tree_node* node = NULL;

    switch(our_side) {
        case RIGHT: {
            node = ptr_on_node->right;

            ptr_on_node->right->parent = NULL;
            ptr_on_node->right = NULL;
                 
            break;
        }

        case LEFT: {            
            node = ptr_on_node->left;

            ptr_on_node->left->parent = NULL;
            ptr_on_node->left = NULL;
                 
            break;
        }
    }

    assert(node != NULL);
    PRINTF("destroy node #3\n");   
    destroy_node(ptr_on_tree, ptr_on_node);

    return node;
}

tree_node* const_zero_left(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed) { 
    switch (ptr_on_node->node_enum.op_enum) {
        case PLUS:  { 
            *changed = true;

            return keep_alive(ptr_on_tree, ptr_on_node, RIGHT); 
        }

        case MINUS: {
            tree_node* right = keep_alive(ptr_on_tree, ptr_on_node, RIGHT);
            tree_node* result = MUL_(create_num(ptr_on_tree, -1), right);
            *changed = true;

            return result;
        }

        case DIV:
        case MUL: {
            tree_node* constanta = create_num(ptr_on_tree, 0); 
            PRINTF("destroy node #4\n");                                              
            destroy_node(ptr_on_tree, ptr_on_node);   
            *changed = true;

            return constanta;   
        }

        // -/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/

        case POW: case LOG: 
        case SIN: case COS: case TG:  
        case CTG: case LN:  case EXP: 
            *changed = false;

            return ptr_on_node;

        default:
            printf(RED "neutral_rules_folding: branch default\n" RESET);
            abort();
    }
}

tree_node* const_one_left(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed) {
    switch (ptr_on_node->node_enum.op_enum) {
        case MUL: {
            tree_node* right = keep_alive(ptr_on_tree, ptr_on_node, RIGHT);
            *changed = true;

            return right;
        }

        case POW: {
            tree_node* constanta = create_num(ptr_on_tree, 1);
            PRINTF("destroy node #5\n");                                               
            destroy_node(ptr_on_tree, ptr_on_node);   
            *changed = true;
                                                                    
            return constanta;   
        }

        // -/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/

        case PLUS: case MINUS: case DIV:
        case LOG:  case SIN:   case COS:  
        case TG:   case CTG:   case LN:   
        case EXP: 
            *changed = false;

            return ptr_on_node;

        default:
            printf(RED "neutral_rules_folding: branch default\n" RESET);
            abort();
    }
}

tree_node* const_zero_right(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed) {
    switch (ptr_on_node->node_enum.op_enum) {
        case PLUS: 
        case MINUS: { 
            *changed = true;

            return keep_alive(ptr_on_tree, ptr_on_node, LEFT); 
        }

        case MUL: {
            tree_node* constanta = create_num(ptr_on_tree, 0);      
            PRINTF("destroy node #6\n");                                         
            destroy_node(ptr_on_tree, ptr_on_node);   
            *changed = true;

            return constanta;   
        }  

        case POW: {
            tree_node* constanta = create_num(ptr_on_tree, 1);  
            PRINTF("destroy node #7\n");                                             
            destroy_node(ptr_on_tree, ptr_on_node);   
            *changed = true;
                                                                    
            return constanta;   
        }

        case DIV:  
            printf(RED "neutral_rules_folding: DIV - right = 0!!!\n" RESET);
            abort();

        // -/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/-/

        case LOG: case SIN: case COS: 
        case TG:  case CTG: case LN:   
        case EXP: 
            *changed = false;

            return ptr_on_node;

        default:
            printf(RED "neutral_rules_folding: branch default\n" RESET);
            abort();
    }
}

tree_node* const_one_right(tree* ptr_on_tree, tree_node* ptr_on_node, bool* changed) {
    switch (ptr_on_node->node_enum.op_enum) {
        case MUL:
        case DIV:
        case POW: {
            *changed = true;

            return keep_alive(ptr_on_tree, ptr_on_node, LEFT);
        }

        case PLUS: case MINUS: case LOG: 
        case SIN:  case COS:   case TG:  
        case CTG:  case LN:    case EXP: 
            *changed = false;

            return ptr_on_node;

        default:
            printf(RED "neutral_rules_folding: branch default\n" RESET);
            abort();
    }
}

trees_arr_struct* taylor_series(tree* ptr_on_tree, uint8_t order) {
    assert(ptr_on_tree != NULL);

    uint8_t classic_order    = order + 1;

    trees_arr_struct* taylor = (trees_arr_struct *)calloc(1, sizeof(trees_arr_struct));
    taylor->trees_arr        = (tree *)calloc(classic_order, sizeof(tree));
    taylor->capacity         = classic_order;
    taylor->size             = 0;

    tree work = {};                                                 
    // создаём ХРАНИЛИЩЕ ЕБАНОЕ для производной. просто структура дерева
    tree_node* root_of_derivative = copy_tree(&work, ptr_on_tree->root);    
    // ПЕРВАЯ ИТЕРАЦИЯ - сгрузить туда САМО дерево (0 производная)

    for (uint8_t i = 0; i < classic_order; i++) {
        if (i > 0) root_of_derivative = differ(&work, root_of_derivative);
        // ЕСЛИ i > 0 сгружаем туда ПРОИЗВОДНУЮ, root_of_derivative = корень этого дерева

        tree* current = &taylor->trees_arr[i]; 
        // выбираем блядский i-ый элемент списка деревьев

        tree_node* term = make_op(current, DIV, copy_tree(current, root_of_derivative),
                                  create_num(current, factorio(i))); 

        // корень выражения делается в дереве current, с КОПИЕЙ производной!!! копией нашей производной
        // а не блядским оригиналом, КОТОРЫЙ МЫ НЕ ТРОГАЕМ!

        current->root = term;
        term->parent = THE_OLDEST;
        taylor->size++;

        optimize_tree(current); 
        // оптимизируем current!!!! 
        // то есть производную в процессе оптимизации МЫ ИСПОРТИТЬ НЕ МОЖЕМ! потому что левый ребёнок
        // .. от copy tree - это КОПИЯ , root_of_derivative не тронут. 
        // на самом деле дерево work нужно чисто для отслеживания size - в целом можно и убрать этот аргумент из функции copy_tree                                  
    }

    return taylor;
}

uint32_t factorio(uint8_t i) {
    if (i == 0) { return 1; }
    if (i == 1) { return 1; }

    return i * factorio(i - 1);
}

bool has_variable(tree_node* node) {
    if (node == NULL)                               return false;
    if (node->nt_struct.node_type_enum == VARIABLE) return true;

    return (has_variable(node->left) || has_variable(node->right));
}