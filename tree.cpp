
#include "tree.h"
#include "reader.h"

#define FPRINTF_MACROS(datatype, specificator)                                                                                                  \
    fprintf(file_pointer,                                                                                                                       \
            "\tnode_%p [label=\"{ <parent> parent = %p | <self_ptr> self_ptr = %p | <node_type> node_type = %s |"                              \
            "<node_val> value = %" #specificator "| { <left> left_child = %p | <right> right_child = %p } }\"];\n",                            \
            ptr_on_node, ptr_on_node->parent, ptr_on_node, ptr_on_node->nt_struct.node_type_string,                                             \
            ptr_on_node->value.datatype, ptr_on_node->left, ptr_on_node->right); 

#define FPRINTF_COLOR_MACROS(datatype, specificator, color, fillcolor)                                                                                                 \
    fprintf(file_pointer,                                                                                                                                              \
            "\tnode_%p [label=\"{ <parent> parent = %p | <self_ptr> self_ptr = %p | <node_type> node_type = %s |"                                                      \
            "<node_val> value = %" #specificator " | { <left> left_child = %p | <right> right_child = %p } }\", "                                                      \
            "color = \"%s\", fillcolor = \"%s\"];\n",                                                                                                                  \
            ptr_on_node, ptr_on_node->parent, ptr_on_node, ptr_on_node->nt_struct.node_type_string,                                                                    \
            ptr_on_node->value.datatype, ptr_on_node->left, ptr_on_node->right, color, fill_color); 

potential_error initialize_tree(tree* ptr_on_tree) {
    assert(ptr_on_tree != NULL && ptr_on_tree != POISON_TREE);

    ptr_on_tree->size = 1; // устанавливаем размер в единичку потому что создаём корень дерева

    tree_node* ptr_on_root_safety = (tree_node *)calloc(1, sizeof(tree_node));
    if (ptr_on_root_safety == NULL) { return CALLOC_FAILED; } // безапасность превыше всего

    ptr_on_tree->root = ptr_on_root_safety; // мы меняем не копию указателя на корень, а прям сам корень

    ptr_on_root_safety->parent                     = THE_OLDEST;
    ptr_on_root_safety->left                       = NULL;
    ptr_on_root_safety->right                      = NULL;    
    ptr_on_root_safety->nt_struct.node_type_enum   = INIT_TYPE;
    ptr_on_root_safety->nt_struct.node_type_string = "INITIALIZED";

    ptr_on_root_safety->node_enum.var_enum         = (vars)0;
    ptr_on_root_safety->value.num                  = 0;

    return OK;
}

void destroy_node(tree* ptr_on_tree, tree_node* ptr_on_node) {
    assert(ptr_on_tree != NULL && ptr_on_tree != POISON_TREE);
    assert(ptr_on_node != NULL);
    assert(ptr_on_node != POISON_NODE);

    if (ptr_on_node->left  != NULL) { destroy_node(ptr_on_tree, ptr_on_node->left);  }
    if (ptr_on_node->right != NULL) { destroy_node(ptr_on_tree, ptr_on_node->right); }

    tree_node* ptr_on_parent = ptr_on_node->parent;
    assert(ptr_on_parent != NULL);

    if (ptr_on_parent != THE_OLDEST) {
        if (ptr_on_parent->left == ptr_on_node)       { ptr_on_parent->left  = NULL; }
        else if (ptr_on_parent->right == ptr_on_node) { ptr_on_parent->right = NULL; }
    }

    ptr_on_node->parent                     = NULL;
    ptr_on_node->nt_struct.node_type_enum   = DESTR_TYPE;
    ptr_on_node->nt_struct.node_type_string = "DESTROYED";
    ptr_on_node->value.num                  = VALUE_DESTROYED;
    ptr_on_node->node_enum.var_enum         = (vars)0;

    free(ptr_on_node);

    ptr_on_tree->size -= 1;
}

tree_node* create_num(tree* ptr_on_tree, TREE_NUM_TYPE num) {
    tree_node* ptr_on_new_node = create_common_part(ptr_on_tree);
    if (ptr_on_new_node == NULL) { return ptr_on_new_node; }

    ptr_on_new_node->nt_struct.node_type_enum   = CONSTANTA;
    ptr_on_new_node->nt_struct.node_type_string = "CONSTANTA";
    ptr_on_new_node->value.num                  = num;

    return ptr_on_new_node;
}

tree_node* create_var(tree* ptr_on_tree, vars var) {
    tree_node* ptr_on_new_node = create_common_part(ptr_on_tree);
    if (ptr_on_new_node == NULL) { return ptr_on_new_node; }

    ptr_on_new_node->nt_struct.node_type_enum   = VARIABLE;
    ptr_on_new_node->nt_struct.node_type_string = "VARIABLE";
    ptr_on_new_node->value.ptr_on_string        = vars_array[var].var_str;

    ptr_on_new_node->node_enum.var_enum = var;

    return ptr_on_new_node;
}

tree_node* create_op(tree* ptr_on_tree, my_operator op) {
    tree_node* ptr_on_new_node = create_common_part(ptr_on_tree);
    if (ptr_on_new_node == NULL) { return ptr_on_new_node; }

    ptr_on_new_node->nt_struct.node_type_enum   = OPERATOR;
    ptr_on_new_node->nt_struct.node_type_string = "OPERATOR";
    ptr_on_new_node->value.ptr_on_string        = operands_array[op].op_str;

    ptr_on_new_node->node_enum.op_enum = op;

    return ptr_on_new_node;
}

tree_node* create_common_part(tree* ptr_on_tree) {
    assert(ptr_on_tree != NULL && ptr_on_tree != POISON_TREE);

    tree_node* ptr_on_new_node = (tree_node *)calloc(1, sizeof(tree_node));
    if (ptr_on_new_node == NULL) { printf("Calloc failed.\n Unlucky brotha\n"); return NULL; }

    ptr_on_new_node->parent = NULL;
    ptr_on_new_node->left   = NULL;
    ptr_on_new_node->right  = NULL;    // ласт три строчки выполняет каллок, но чтоб наверняка и читаемость лучше
    ptr_on_tree->size += 1;            // увеличили размер нашего дерева

    return ptr_on_new_node;

    // ANCHOR - в этой функции мы не привязываем узел дерева к уже существующим браткам
}

potential_error connect_node(tree_node* ptr_on_parent, tree_node* node_to_connect, side side) {
    assert(ptr_on_parent != NULL          && node_to_connect != NULL &&
           ptr_on_parent != POISON_NODE   && node_to_connect != POISON_NODE);

    potential_error check_parent_status = check_parent(ptr_on_parent, side);
    if (check_parent_status != OK ) { return check_parent_status; }

    potential_error check_tobelinked_node_status = check_tobelinked_node(node_to_connect);
    if (check_tobelinked_node_status != OK) { return check_tobelinked_node_status; }
    
    if (ptr_on_parent == node_to_connect)   { return RING_DETECTED; } // попытка подключить узел к самому себе (кольцо)

    node_to_connect->parent = ptr_on_parent;

    if (side == LEFT)  { ptr_on_parent->left  = node_to_connect; }
    if (side == RIGHT) { ptr_on_parent->right = node_to_connect; }

    return OK;
}

potential_error check_parent(tree_node* ptr_on_parrent, side side) {
    assert(ptr_on_parrent != NULL && ptr_on_parrent != POISON_NODE);                    // сам указатель не нуль и не разрушен

    if (side != LEFT && side != RIGHT)                     { return WHAT_THE_SIDE; }    // неизвестная сторона

    // if (ptr_on_parrent->parent == NULL)                 { return UNCONNECTED_NODE; } // узел должен быть подсоединен

    // выключаем эту хуйню - узел МОЖНО подключать к висячему родителю

    if ((ptr_on_parrent->parent == ptr_on_parrent->left 
      || ptr_on_parrent->parent == ptr_on_parrent->right) 
      && ptr_on_parrent->parent != NULL)   { return SPOILED_NODE; }     // парент должен быть не равен ни одному из детей

    if (ptr_on_parrent == ptr_on_parrent->parent 
     || ptr_on_parrent == ptr_on_parrent->right 
     || ptr_on_parrent == ptr_on_parrent->left)            { return RING_DETECTED; }    //  сам узел не может являться для себя родителем и любым из детей

    if (ptr_on_parrent->left  != NULL 
    && (ptr_on_parrent->left  == ptr_on_parrent->right))   { return LEFT_EQ_RIGHT; }    //  левый и правый ребенок быть равны не могут

    if (side == LEFT  && ptr_on_parrent->left  != NULL)    { return LEFT_BUSY; }        //  левый ребенок занят
    if (side == RIGHT && ptr_on_parrent->right != NULL)    { return RIGHT_BUSY; }       //  правый ребенок занят

    return OK;
}

potential_error check_tobelinked_node(tree_node* node_to_connect) {
    assert(node_to_connect != NULL && node_to_connect != POISON_NODE);

    if (node_to_connect->parent == THE_OLDEST) { return ITS_A_ROOT; } // это корень

    if (node_to_connect->parent != NULL)       { return ALREADY_HAS_PARENT; } // уже есть родитель

    // if (node_to_connect->left    != NULL 
    //  || node_to_connect->right   != NULL)       { return CONNECT_FIRST_THEN_ADD; } // сначала подключи узел, потом уже добавляй детей

    // можно подключать узел у которого уже есть ДЕТИ!
    return OK;
}

potential_error dump_node(tree_node* ptr_on_node, FILE* file_pointer) {
    assert(ptr_on_node != NULL && ptr_on_node && POISON_NODE && file_pointer != NULL);

    if (ptr_on_node->parent == THE_OLDEST)                            { node_fprintf(file_pointer, ptr_on_node, "#a37140", "#cc8e50"); }
    else if (ptr_on_node->left == NULL && ptr_on_node->right == NULL) { node_fprintf(file_pointer, ptr_on_node, "#6d576d", "#937593"); }
    else                                                              { node_fprintf(file_pointer, ptr_on_node, NULL, NULL);               }

    if (ptr_on_node->left != NULL) {
        fprintf(file_pointer, "\tnode_%p:left -> node_%p:n [color = \"#085338\"];\n", ptr_on_node, ptr_on_node->left);
        dump_node(ptr_on_node->left, file_pointer);
    }

    if (ptr_on_node->right != NULL) {
        fprintf(file_pointer, "\tnode_%p:right -> node_%p:n [color = \"#620b0b\"];\n", ptr_on_node, ptr_on_node->right);
        dump_node(ptr_on_node->right, file_pointer);
    }

    return OK;
}

potential_error node_fprintf(FILE* file_pointer, tree_node* ptr_on_node, const char* color, const char* fill_color) {
    assert(file_pointer != NULL);
    assert(ptr_on_node  != NULL);

    if (color == NULL && fill_color == NULL) {
        potential_error no_color_status = no_color_fprintf(ptr_on_node, file_pointer);
        if (no_color_status != OK) { return no_color_status; }
    }

    else if (color != NULL && fill_color != NULL) {
        potential_error color_status = color_fprintf(ptr_on_node, file_pointer, color, fill_color);
        if (color_status != OK) { return color_status; }
    }

    else { 
        printf("color = %s, а fill_color = %s\n"
               "Такое не предусмотрено\n", color, fill_color); 

        return INCORR_COL_FCOL; 
    }

    return OK;
}

potential_error no_color_fprintf(tree_node* ptr_on_node, FILE* file_pointer) {
    assert(ptr_on_node  != NULL);
    assert(file_pointer != NULL);

    if (ptr_on_node->nt_struct.node_type_enum == OPERATOR)         { FPRINTF_MACROS(ptr_on_string, s) }
    else if (ptr_on_node->nt_struct.node_type_enum  == VARIABLE)  { FPRINTF_MACROS(ptr_on_string, s) }
    else if (ptr_on_node->nt_struct.node_type_enum  == CONSTANTA) { FPRINTF_MACROS(num, lf) }

    else { 
        printf("NODE_FPRINTF: ptr_on_node type = %d\n"
                "Он является недопустимым\n", ptr_on_node->nt_struct.node_type_enum); 

        return INCORR_NODE_TYPE; 
    }

    return OK;
}

potential_error color_fprintf(tree_node* ptr_on_node, FILE* file_pointer, 
                              const char* color, const char* fill_color) 
{   
    assert(ptr_on_node != NULL && file_pointer != NULL);
    assert(color       != NULL && fill_color   != NULL);

    if (ptr_on_node->nt_struct.node_type_enum  == OPERATOR)        { FPRINTF_COLOR_MACROS(ptr_on_string, s,  color, fill_color) }
    else if (ptr_on_node->nt_struct.node_type_enum  == VARIABLE)  { FPRINTF_COLOR_MACROS(ptr_on_string, s,  color, fill_color) }
    else if (ptr_on_node->nt_struct.node_type_enum  == CONSTANTA) { FPRINTF_COLOR_MACROS(num, lf, color, fill_color) }

    else { 
        printf("NODE_FPRINTF: ptr_on_node type = %d\n"
                "Он является недопустимым\n", ptr_on_node->nt_struct.node_type_enum); 

        return INCORR_NODE_TYPE; 
    }

    return OK;
}

potential_error dump_tree(tree* ptr_on_tree, const char* filename) {
    assert(ptr_on_tree != NULL && ptr_on_tree != POISON_TREE);
    assert(filename != NULL);

    FILE* file_pointer = fopen(filename, "w");

    if (file_pointer == NULL) { return FILE_NOT_OPENNED; }
    
    fprintf(file_pointer, "digraph binary_tree { rankdir=TB; nodesep=2; splines=line; bgcolor=\"#D3D3D3\"\n\t"
                          "node [shape=record, style=\"rounded, filled\",\n\t"
                          "fillcolor=\"#497f4c\",\n\tcolor=\"#355E3B\",\n\tfontcolor=\"#D3D3D3\"];\n");

    tree_node* ptr_on_root = ptr_on_tree->root;
    potential_error dump_node_status = dump_node(ptr_on_root, file_pointer);

    fprintf(file_pointer, "}\n");
    fclose(file_pointer);

    return dump_node_status;
}

int build_svg(const char* dot_file, char* svg_name) {
    assert(dot_file != NULL && svg_name != NULL);

    static int counter = 0;

    mkdir(LOG_DIRNAME, 0777);

    time_t now             = time(NULL);
    struct tm* time_struct = localtime(&now);

    char time_buffer[32];
    strftime(time_buffer, sizeof(time_buffer), "%Y%m%d_%H%M%S", time_struct);

    snprintf(svg_name, MAX_SVG_NAMESIZE, "tree_dump_%s_%d.svg", time_buffer, counter++);

    char terminal_line[TERMINAL_MAX_LINE];
    snprintf(terminal_line, sizeof(terminal_line), "dot -Tsvg \"%s\" -o \"%s/%s\"", 
             dot_file, LOG_DIRNAME, svg_name);

    return system(terminal_line);
}

potential_error make_html(const char* filename, const char* svg_path, const char* svg_name) {
    static int dump_counter = 0;

    FILE* file_pointer = NULL;
    if (dump_counter == 0) { file_pointer = fopen(filename, "w"); }
    else                   { file_pointer = fopen(filename, "a"); }
    
    if (file_pointer == NULL) { return FILE_NOT_OPENNED; }

    if (dump_counter == 0) {
        fprintf(file_pointer,
            "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n\t<meta charset=\"UTF-8\">\n"
            "\t<title>List of tree dumps</title>\n"
            "\t<link rel=\"stylesheet\" href=\"%s\">\n"
            "</head>\n\n<body>\n", CSS_FILENAME);
    }

    fprintf(file_pointer, "\t<div class=\"dump\">\n\t\t<h3 class=\"dump_h3\">Dump number %d</h3>\n", dump_counter);
    fprintf(file_pointer, "\t\t<img src=\"%s/%s\" alt=\"Dump %d\" width=\"1440\" height=\"480\">\n", svg_path, svg_name, dump_counter);
    fprintf(file_pointer, "\t</div>\n");

    fclose(file_pointer);
    dump_counter++;

    return OK;
}

potential_error find_mutual_path(tree_node* first_node, tree_node* second_node, size_t tree_size) {
    assert(first_node != NULL && second_node != NULL);

    size_t first_depth = find_node_depth(first_node, tree_size);

    printf("\nДошли до корня дерева\n");
    printf("Первая глубина: <%zu>\n", first_depth);
    printf("===========================================\n");

    size_t second_depth = find_node_depth(second_node, tree_size);

    printf("Дошли до корня дерева\n");
    printf("Вторая глубина: <%zu>\n", second_depth);
    printf("===========================================\n");

    align_nodes(&(first_node), &(second_node), &first_depth, &second_depth);

    while (second_node->parent != first_node->parent) {
        second_node = second_node->parent;
        first_node  = first_node->parent;
    }

    assert(first_depth >= 0 && second_depth >= 0);

    while (first_node->parent != second_node->parent) {
        first_node  = first_node->parent;
        second_node = second_node->parent;
    }

    printf(PURPLE "\n\nANSWER IS: ->>>\n" RESET);
    console_node_dump(first_node->parent);

    return OK;
}

size_t find_node_depth(tree_node* node, size_t tree_size) {
    tree_node* curr_node = node;
    size_t first_depth = 0;

    // STUB хочу узнать глубину до верха

    while (curr_node->parent != THE_OLDEST) {
        assert(curr_node != NULL); // базовый ассерт
        assert(first_depth <= tree_size); // проверка на потенциальные циклы

        curr_node = curr_node->parent;
        first_depth += 1;
    }

    return first_depth;
}

void align_nodes(tree_node** first_node, tree_node** second_node, 
                 size_t* first_depth, size_t* second_depth) {
    assert(first_node  != NULL && second_node  != NULL);
    assert(*first_node != NULL && *second_node != NULL);

    while (*first_depth > *second_depth) {
        *first_node = (*first_node)->parent;
        *first_depth -= 1;
    }
    
    while (*second_depth > *first_depth) {
        *second_node = (*second_node)->parent;
        *second_depth -= 1;
    }
}

void console_node_dump(tree_node* node) {
    assert(node != NULL );

    // STUB - сделать обработку destroyed узлов

    printf(RED"==============================================================\n" RESET);
    if (node->parent == THE_OLDEST) { printf(BLUE "\tРодитель узла: <THE OLDEST>\n" RESET); }
    else                            { printf(DARK_PURPLE "\tРодитель узла: <%p>\n" RESET, node->parent); }

    printf(PURPLE "\tАдрес узла: <%p>\n" RESET, node);

    switch (node->nt_struct.node_type_enum) {
        case INIT_TYPE:
            printf(GREEN "\tТип узла: ТОЛЬКО СОЗДАЛ>\n" RESET);
            printf(BLUE "\tДата в узле: <%lf>\n", node->value.num);

            break;

        case OPERATOR:
            printf(GREEN "\tТип узла: операнд\n" RESET);
            printf(BLUE "\tДата в узле: <%s>\n", node->value.ptr_on_string);

            break;

        case VARIABLE:  
            printf(GREEN "\tТип узла: переменная\n" RESET);
            printf(BLUE "\tДата в узле: <%s>\n", node->value.ptr_on_string);

            break;

        case CONSTANTA:
            printf(GREEN "\tТип узла: константа\n" RESET);
            printf(BLUE "\tДата в узле: <%lf>\n", node->value.num);

            break;

        case DESTR_TYPE:
            printf(GREEN "\tТип узла: РАЗРУШИЛИ\n" RESET);
            printf(BLUE "\tДата в узле: <%lf>\n", node->value.num);
            
            break;

        default:
            printf(RED "branch default in console_node_dump !!!\n" RESET);
            abort();
    }

    printf(ORANGE "\tЛевый ребенок узла: <%p>\n"  RESET,   node->left);
    printf(ORANGE "\tПравый ребенок узла: <%p>\n" RESET,   node->right);
    printf(RED "==============================================================\n\n\n" RESET);
} 

size_t min(size_t value_1, size_t value_2) {
    if (value_1 < value_2) { return value_1;  }
    
    return value_2;
}

size_t max(size_t value_1, size_t value_2) {
    if (value_1 > value_2) { return value_1; }

    return value_2;
}