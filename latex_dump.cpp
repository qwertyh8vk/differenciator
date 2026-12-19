#include "tree.h"
#include "latex_dump.h"
#include "reader.h"

const char* phrases[] = {
    "Рассмотрим вот такое исходное выражение:",
    "Это тебе блять не в Мирыч сходить! Как это тейлорить? Да вот так:",
    "Ну, дружище, не благодари:",
    "Тут даже замечать не нужно: это видно слепому!",
    "Действительно, по завещаниям Тейлора:",
    "Применяя стандартные техники, получим:",
    "Без суеты, заметим, что",
    "Как учили на КВМ; шучу, в 110 КПМ:",
    "Так, методом пристального взгляда:",
    "Слушай, парень, сними линзы, мой совет.",
};

const uint8_t phrases_size = sizeof(phrases) / sizeof(phrases[0]);

potential_error gnu_latex_dump(const char* filename, trees_arr_struct* trees_arr, destination dest) {
    assert(filename != NULL && trees_arr != NULL);

    switch(dest) {
        case GNU:   execute_dump(filename, trees_arr, GNU);   break;
        case LATEX: execute_dump(filename, trees_arr, LATEX); break;
        default:
            printf(YELLOW "gnu_latex_dump: unknown dest\n" RESET);
            abort();
    }

    return OK;
}

potential_error execute_dump(const char* filename, trees_arr_struct* trees_arr, destination dest) {
    FILE* file = fopen(filename, "w");

    if (file == NULL) { return FILE_NOT_OPENNED; }
    int initial_need = 0; // внешние скобки никому нах не сдались

    switch (dest) {
        case GNU:   
            for (uint8_t i = 0; i < trees_arr->capacity; i++) {
                write_equation_in_common(file, trees_arr->trees_arr[i].root, initial_need); 
                fprintf(file, "\n");
            }

            break;

        case LATEX: 
            for (uint8_t i = 0; i < trees_arr->capacity; i++) {
                write_equation_in_latex(file, trees_arr->trees_arr[i].root, initial_need); 
                fprintf(file, "\n");
            }

            break;

        default: 
            printf(PURPLE "unknown mode!\naborting\n" RESET);
            abort();
    }

    fclose(file);

    return OK;
}

int priority_latex(tree_node* node) {
    switch (node->nt_struct.node_type_enum) {
        case CONSTANTA: 
            if (node->value.num < 0) { return 1; }
            return 5;

        case VARIABLE: return 5;

        case OPERATOR:
            switch(node->node_enum.op_enum) {
                case PLUS: 
                case MINUS: return 1;

                case MUL:   return 2;

                case DIV:   return 3;

                case POW: 
                case EXP:   return 4;

                case SIN: case COS:
                case TG:  case CTG:
                case LN:  case LOG:  
                            
                            return 5;    // sin, cos, tg, ctg, ln, log
                default:
                    printf(RED "priority_of: OPERATOR default branch\n" RESET);
                    abort();
            }

        default:
            printf(RED "priority_of: default branch\n" RESET);
            abort();
    }   
}

int priority_common(tree_node* node) {
    switch (node->nt_struct.node_type_enum) {
        case CONSTANTA: 
            if (node->value.num < 0) { return 1; }

            return 5;

        case VARIABLE: return 5;

        case OPERATOR:
            switch(node->node_enum.op_enum) {
                case PLUS: 
                case MINUS: return 2;

                case MUL:  
                case DIV:   return 3;

                case POW:   return 4;

                case EXP: case SIN: case COS:
                case TG:  case CTG: case LN:  
                case LOG:  
                            return 5;    // sin, cos, tg, ctg, ln, log

                default:
                    printf(RED "priority_of: OPERATOR default branch\n" RESET);
                    abort();
            }

        default:
            printf(RED "priority_of: default branch\n" RESET);
            abort();
    }   
}

void write_equation_in_latex(FILE* file, tree_node* node, int need) {
    bool wrap = priority_latex(node) < need;
    if (wrap) { fputs("\\left(", file); }

    switch (node->nt_struct.node_type_enum) {
        case CONSTANTA: fprintf(file, "%lg", node->value.num);           break;
        case VARIABLE:  fprintf(file, "%s",  node->value.ptr_on_string); break;

        case OPERATOR:
            switch(node->node_enum.op_enum) {
                case PLUS:  write_equation_in_latex(file, node->left, 1); fputs(" + ", file);      write_equation_in_latex(file, node->right, 1); break;
                case MINUS: write_equation_in_latex(file, node->left, 1); fputs(" - ", file);      write_equation_in_latex(file, node->right, 2); break;
                case MUL:   write_equation_in_latex(file, node->left, 2); fputs(" \\cdot ", file); write_equation_in_latex(file, node->right, 2); break;

                case DIV:   fputs("\\frac{", file); write_equation_in_latex(file, node->left, 0);
                            fputs("}{", file); write_equation_in_latex(file, node->right, 0); fputs("}", file); break;

                case POW:   write_equation_in_latex(file, node->left, 5); fputs("^{", file); 
                            write_equation_in_latex(file, node->right, 0); fputs("}", file); break;
                
                case EXP:   fputs("e^{", file); write_equation_in_latex(file, node->left, 0); fputs("}", file); break;

                case SIN:   fputs("\\sin\\left(", file);  write_equation_in_latex(file, node->left, 0); fputs("\\right)", file); break;
                case COS:   fputs("\\cos\\left(", file);  write_equation_in_latex(file, node->left, 0); fputs("\\right)", file); break;
                case TG:    fputs("\\tg\\left(",  file);  write_equation_in_latex(file, node->left, 0); fputs("\\right)", file); break;
                case CTG:   fputs("\\ctg\\left(", file);  write_equation_in_latex(file, node->left, 0); fputs("\\right)", file); break;
                case LN:    fputs("\\ln\\left(",  file);  write_equation_in_latex(file, node->left, 0); fputs("\\right)", file); break;

                case LOG:   fputs("\\log_{",  file); write_equation_in_latex(file, node->left, 0); fputs("}\\left(", file); 
                            write_equation_in_latex(file, node->right, 0); fputs("\\right)", file); break;
                
                default:
                            printf(RED "%d | write_equation_in_latex: default branch\n" RESET, node->node_enum.op_enum);
                            abort();
            }

            break;

        case INIT_TYPE:
        case DESTR_TYPE:
        default:
            printf(RED "write_equation_in_latex: default branch\n" RESET);
            abort();
    }

    if (wrap) fputs("\\right)", file);
}

void write_equation_in_common(FILE* file, tree_node* node, int need) {
    bool wrap = priority_common(node) < need;
    if (wrap) { fputs("(", file); }

    switch (node->nt_struct.node_type_enum) {
        case CONSTANTA: fprintf(file, "%lg", node->value.num);           break;
        case VARIABLE:  fprintf(file, "%s",  node->value.ptr_on_string); break;

        case OPERATOR:
            switch(node->node_enum.op_enum) {
                case PLUS:  write_equation_in_common(file, node->left, 2); fputs("+", file); write_equation_in_common(file, node->right, 2); break;
                case MINUS: write_equation_in_common(file, node->left, 2); fputs("-", file); write_equation_in_common(file, node->right, 3); break;
                case MUL:   write_equation_in_common(file, node->left, 3); fputs("*", file); write_equation_in_common(file, node->right, 3); break;

                case DIV:   write_equation_in_common(file, node->left, 3); fputs("/", file); write_equation_in_common(file, node->right, 4); break;
                case POW:   write_equation_in_common(file, node->left, 5); fputs("**", file); write_equation_in_common(file, node->right, 0); break;
                
                case EXP:   fputs("exp(", file);  write_equation_in_common(file, node->left, 0); fputs(")", file);  break;
                case SIN:   fputs("sin(", file);  write_equation_in_common(file, node->left, 0); fputs(")", file);  break;
                case COS:   fputs("cos(", file);  write_equation_in_common(file, node->left, 0); fputs(")", file);  break;
                case TG:    fputs("tg(",  file);  write_equation_in_common(file, node->left, 0); fputs(")", file);  break;
                case CTG:   fputs("ctg(", file);  write_equation_in_common(file, node->left, 0); fputs(")", file);  break;
                case LN:    fputs("log(", file);  write_equation_in_common(file, node->left, 0); fputs(")", file);  break;

                case LOG:   fputs("log10(", file); write_equation_in_common(file, node->right, 0); fputs(") /", file);
                            fputs("log10(", file); write_equation_in_common(file, node->left, 0); fputs(")", file); break;
                
                default:
                            printf(RED "%d | write_equation_in_common: default branch\n" RESET, node->node_enum.op_enum);
                            abort();
            }

            break;

        case INIT_TYPE:
        case DESTR_TYPE:
        default:
            printf(RED "write_equation_in_common: default branch\n" RESET);
            abort();
    }

    if (wrap) fputs(")", file);
}

// void gen_latex(const char* latex_name, const char* equations_filename, uint8_t trees_amount) {
//     assert(equations_filename != NULL && latex_name != NULL);
//     FILE* file = fopen(latex_name, "w");

//     char* ptr_on_derivs[TAYLOR_ACCURACY + 1] = {};
//     // заполнил массив указателей на производные

//     fill_ptr_on_derivs_arr(ptr_on_derivs, equations_filename);

//     gen_latex_header(file);
//     gen_latex_body(file, ptr_on_derivs, trees_amount);

//     fclose(file);
// }


char** gen_latex(const char* latex_name, const char* equations_filename, uint8_t trees_amount) {
    assert(equations_filename != NULL && latex_name != NULL);
    FILE* file = fopen(latex_name, "w");

    char** ptr_on_derivs = (char **)calloc(trees_amount, sizeof(char *));
    // заполнил массив указателей на производные

    fill_ptr_on_derivs_arr(ptr_on_derivs, equations_filename, trees_amount);

    gen_latex_header(file);
    gen_latex_body(file, ptr_on_derivs, trees_amount);

    fclose(file);

    return ptr_on_derivs;
}

void fill_ptr_on_derivs_arr(char** ptr_on_derivs, const char* equations_filename, uint8_t trees_amount) {
    size_t infix_string_size = 0;

    char* all_equations = read_string_from_file(equations_filename, &infix_string_size);
    char* in_input_ptr = all_equations;

    char* buffer = (char *)calloc(infix_string_size + 1, sizeof(char));
    assert(buffer != NULL);
    char* in_buffer_ptr = buffer;

    int derivs_index = 0;

    ptr_on_derivs[derivs_index++] = buffer;

    for(; *in_input_ptr != '\0'; in_input_ptr++) {
        if (*in_input_ptr == '\n') {
            *in_buffer_ptr++ = '\0';
            if (derivs_index < trees_amount) { ptr_on_derivs[derivs_index++] = in_buffer_ptr; }
        }

        else { *in_buffer_ptr++ = *in_input_ptr; }
    }

    *in_buffer_ptr = '\0';
}

void gen_latex_header(FILE* file) {
    fprintf(file, "\\documentclass[a4paper, 12pt]{article}\n"
                  "\\usepackage[english,russian]{babel}\n"
                  "\\usepackage{amsmath}\n"
                  "\\usepackage[regular]{newcomputermodern}\n"
                  "\\usepackage{microtype}\n"
                  "\\usepackage{graphicx}\n"
                  "\\usepackage{xcolor}\n"
                  "\\usepackage{svg}\n"
                  "\\usepackage[top=1cm,bottom=1cm,left=1.5cm,right=1.5cm]{geometry}\n\n");

    fprintf(file, "\\begin{document}\n\n"
                  "\\begin{titlepage}\n\n");

    fprintf(file, "\t\\centering\n"
                  "\t\\vspace*{3cm}\n\n"
                  "\t{\\scshape\\Huge РТ Продва 2026 \\par}\n"
                  "\t\\vspace{2cm}\n\n");
    
    fprintf(file, "\t{\\color{black}\\rule{\\textwidth}{1.5pt}}\\\\[0.6cm]\n"
                  "\t{\\Huge\\bfseries Дифференциатор\\par}\n"
                  "\t\\vspace{0.3cm}\n"
                  "\t{\\Large\\itshape Или как я письмак сдавать буду\\par}\n"
                  "\t\\vspace{0.3cm}\n"
                  "\t{\\color{black}\\rule{\\textwidth}{1.5pt}}\n\n");

    fprintf(file, "\t\\begin{figure}[h]\n"
                  "\t\t\\centering\n"
                  "\t\t\\includesvg[width=0.75\\linewidth]{differ.svg}\n"
                  "\t\t\\caption{Дифференциатор напряжений}\n"
                  "\t\\end{figure}\n\n");
     
    fprintf(file, "\t\\vfill\n"
                  "\t\\begin{flushright}\n"
                  "\t\t{\\large Выполнил: \\textbf{Арсений THE Sucker}\\\\\n"
                  "\t\tРуководитель: \\textbf{Ded a.k.a. Её Жесть}}\n"
                  "\t\\end{flushright}\n\n");
    
    fprintf(file, "\\end{titlepage}\n\n");
}

void gen_latex_body(FILE* file, char** strings_array, uint8_t strings_array_size) {
    assert(strings_array != NULL);

    srand((unsigned int)time(NULL));
    int index = 0;
    int prev_index = 1;

    for (uint8_t i = 0; i < strings_array_size; i++) {
        if (i != 0) {
            index = 1 + rand() % (phrases_size - 1);
            if (index == prev_index) { index = 1 + rand() % (phrases_size - 1) ; }
            prev_index = index;
        }

        fprintf(file, "\\begin{center}\n"
                      "\t{\\large %s \\par}\n"
                      "\\end{center}\n\n", phrases[index]);

        fprintf(file, "{\\large\\[%s\\]}\n\n\\vspace{0.45em}\n\n", strings_array[i]);
        
    }

    fprintf(file, "\\begin{figure}[h]\n"
                  "\t\\centering\n"
                  "\t\\includegraphics[width=0.7\\textwidth]{func_graph.png}\n"
                  "\t\\caption{исходный + тейлор + касалОЧКА}\n"
                  "\\end{figure}\n");

    fprintf(file, "\\end{document}");
}
