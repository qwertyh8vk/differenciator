potential_error gnu_latex_dump(const char* filename, trees_arr_struct* trees_arr, destination dest);
potential_error execute_dump(const char* filename, trees_arr_struct* trees_arr, destination dest);

int    priority_common(tree_node* node);
int    priority_latex(tree_node* node);
    
void   write_equation_in_latex(FILE* file, tree_node* node, int need);
void   write_equation_in_common(FILE* file, tree_node* node, int need);

char** gen_latex(const char* latex_name, const char* equations_filename, uint8_t trees_amount);
void   gen_latex_header(FILE* file);
void   gen_latex_body(FILE* file, char** strings_array, uint8_t strings_array_size);

void   fill_ptr_on_derivs_arr(char** ptr_on_derivs, const char* equations_filename, uint8_t trees_amount);
void   fill_strings_array(char** strings_array, char* all_equations, 
                        size_t original_string_size, uint8_t strings_array_size);

// int    gen_gnuplot(const char* taylor_string, const char* original_equation);