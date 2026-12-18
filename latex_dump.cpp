#include "tree.h"
#include "latex_dump.h"
#include "reader.h"

#define MAX_EQUATION_LENGTH 2048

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

potential_error gnu_latex_dump(const char* gnu_filename, const char* latex_filename, trees_arr_struct* trees_arr) {
    assert(latex_filename != NULL && gnu_filename != NULL && trees_arr != NULL);

    execute_dump(gnu_filename,   trees_arr, GNU);
    execute_dump(latex_filename, trees_arr, LATEX);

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

char** gen_latex(const char* latex_name, const char* equations_filename, uint8_t trees_amount) {
    assert(equations_filename != NULL && latex_name != NULL);

    size_t infix_string_size = 0;
    FILE* file = fopen(latex_name, "w");

    // прочитал ТУПО ВСË, что было в файле! количество прочитанных байт сохранили
    char* all_equations = read_string_from_file(equations_filename, &infix_string_size);

    // закаллокать массив указателей на строки, количество строк = размер trees_arr_size
    char** strings_array = (char **)calloc(trees_amount, sizeof(char *));

    // заполнить массив strings_array
    fill_strings_array(strings_array, all_equations, infix_string_size, trees_amount);

    // задампить (для начала с одной и той же строкой) (потому что у нас есть массив всех уравнений)
    gen_latex_header(file);
    gen_latex_body(file, strings_array, trees_amount);

    fclose(file);

    return strings_array;
}

void fill_strings_array(char** strings_array, char* all_equations, 
                        size_t original_string_size, uint8_t strings_array_size) 
{
    assert(strings_array != NULL && all_equations != NULL);

    char   equation[MAX_EQUATION_LENGTH] =  {};
    int    symbols_read = 0;
    size_t parsed = 0;

    // все проблемсы будут вот здесеньки
    for (uint8_t i = 0; i < strings_array_size && parsed < original_string_size; i++) {
        symbols_read = 0;
        int res = sscanf(all_equations, "%2047[^\n]%n", equation, &symbols_read);
        if (res == EOF) { break; }

        strings_array[i] = (char *)calloc((size_t)symbols_read + 1, sizeof(char));
        if (!strings_array[i]) { abort(); }
        memcpy(strings_array[i], equation, (size_t)symbols_read);
        strings_array[i][symbols_read] = '\0';

        parsed += (size_t)symbols_read;
        all_equations += symbols_read;

        assert(*all_equations == '\n' || *all_equations == '\0');

        // перешагиваем через ёбанный слешн
        if (*all_equations == '\n') {
            all_equations++;
            parsed++;
        }
    }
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

int gen_gnuplot(char** strings_array, const char* expansion_point, uint8_t string_array_length) {
    assert(strings_array != NULL);

    mkdir("gnu_graphics", 0755);

    FILE *script_file = fopen("gnu_graphics/plot.gp", "w");
    if (script_file == NULL) { printf(RED "gen_gnuplot: file not openned\n" RESET); return -1; }

    fprintf(script_file, "set terminal png size 800, 600\n");
    fprintf(script_file, "set output 'gnu_graphics/func_graph.png'\n");
    fprintf(script_file, "set xrange [-5:5]\n");
    fprintf(script_file, "set samples 1200\n");
    fprintf(script_file, "set grid\n");
    fprintf(script_file, "a = 1.0*(%s)\n", expansion_point);

    for (size_t order = 0; order < string_array_length; order++) {
        fprintf(script_file, "f%zu(x) = %s\n", order, strings_array[order]);
    }

    fprintf(script_file, "taylor(x) = ");
    for (size_t order = 0; order < string_array_length; order++) {
        const char* separator = "\0";
        if (order == 0) { separator = "";    }
        else            { separator = " + "; }
        fprintf(script_file, "%sf%zu(a)*(x-a)**%zu", separator, order, order);
    }

    fprintf(script_file, "\n");
    fprintf(script_file, "tangent(x) = f0(a) + f1(a)*(x-a)\n");
    fprintf(script_file, "plot f0(x) title 'f(x)', taylor(x) title 'Taylor', tangent(x) title 'Kasatelnaya'\n");

    fclose(script_file);

    return system("gnuplot gnu_graphics/plot.gp");
}