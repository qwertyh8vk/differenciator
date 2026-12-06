/*

вход: [-]2^3^2

выражение()
│ вызываю слагаемое()
│
├─ слагаемое()
│  │ вызываю унарное()
│  │
│  ├─ унарное() #1                      вход: [-]2^3^2
│  │    подсмотрел '-' → съедаю
│  │    вход: -[2]^3^2
│  │    вызываю унарное() для операнда
│  │
│  │  ├─ унарное() #2                   вход: [2]^3^2
│  │  │    подсмотрел '2', это не '-' → вызываю степень()
│  │  │
│  │  │  ├─ степень() #A                вход: [2]^3^2
│  │  │  │    вызываю множитель()
│  │  │  │    множитель: цифра → лист(2)   вход: 2[^]3^2
│  │  │  │    подсмотрел '^' → съедаю      вход: 2^[3]^2
│  │  │  │    вызываю унарное() для показателя
│  │  │  │
│  │  │  │  ├─ унарное() #3             вход: [3]^2
│  │  │  │  │    '3' не '-' → вызываю степень()
│  │  │  │  │
│  │  │  │  │  ├─ степень() #B          вход: [3]^2
│  │  │  │  │  │    множитель → лист(3)      вход: 3[^]2
│  │  │  │  │  │    подсмотрел '^' → съедаю  вход: 3^[2]
│  │  │  │  │  │    вызываю унарное() для показателя
│  │  │  │  │  │
│  │  │  │  │  │  ├─ унарное() #4       вход: [2]
│  │  │  │  │  │  │    '2' не '-' → вызываю степень()
│  │  │  │  │  │  │
│  │  │  │  │  │  │  ├─ степень() #C    вход: [2]
│  │  │  │  │  │  │  │    множитель → лист(2)   вход: 2[конец]
│  │  │  │  │  │  │  │    подсмотрел конец, это не '^'
│  │  │  │  │  │  │  │ ← возвращаю лист(2)
│  │  │  │  │  │  │
│  │  │  │  │  │  │ ← унарное #4 возвращает лист(2)
│  │  │  │  │  │
│  │  │  │  │  │    собираю ^(3, 2)
│  │  │  │  │  │ ← степень #B возвращает ^(3,2)
│  │  │  │  │
│  │  │  │  │ ← унарное #3 возвращает ^(3,2)
│  │  │  │
│  │  │  │    собираю ^(2, ^(3,2))
│  │  │  │ ← степень #A возвращает ^(2,^(3,2))
│  │  │
│  │  │ ← унарное #2 возвращает ^(2,^(3,2))
│  │
│  │    оборачиваю: neg( ^(2,^(3,2)) )
│  │ ← унарное #1 возвращает neg(^(2,^(3,2)))
│
│    подсмотрел конец, это не '*' и не '/' → цикл не запускается
│ ← слагаемое возвращает neg(^(2,^(3,2)))
│
│ подсмотрел конец, это не '+' и не '-' → цикл не запускается
│ ← выражение возвращает neg(^(2,^(3,2)))

проверка: вход съеден целиком → успех

*/

#include "tree.h"
#include "reader.h"
#include "differ.h"

typedef struct {
    const char* string;
    size_t      index;
    size_t      ssize;
    tree*       tree;
} sstruct;

// string struct

tree_node* full_parse(const char* preorder_string, size_t ps_length) {
    // пока строка не закончилась
    size_t index = 0;

    while (index < ps_length) {
        // вызови term
    }
}

tree_node* expr(sstruct* s)   {
    // делегируем слагаемому в любом случае
}

tree_node* term()   {
    // делегируем унарному, если 
}

tree_node* unary(sstruct* s)  {
    // делегируем степени
    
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
    // делегируем множителю

    assert(s != NULL);
    assert(s->index < s->ssize);

    tree_node* factor_returned_us = factor(s);
    assert(factor_returned_us != NULL);

    if (s->string[s->index] == '^') {
        s->index++; // съели ^

        tree_node* unary_returned_us = unary(s);
        assert(unary_returned_us != NULL);

        tree_node* degree_node = make_op(s->tree, POW, factor_returned_us, unary_returned_us);
        assert(degree_node != NULL);
        // 2^3^2

        return degree_node;
    }
    
    return factor_returned_us;
}

tree_node* factor(sstruct* s) {
    // больше делегировать некому (ток вызывать expression)

    assert(s != NULL);
    assert(s->index < s->ssize);

    if (s->string[s->index] == '(') {
        tree_node* root_of_expr = expr(s);
        assert(root_of_expr != NULL);
        assert(s->string[s->index] == ')');

        s->index++; // съели )

        return root_of_expr;
    }

    char* end_ptr = (char *)0xBADBEEF;
    double num = strtod(s->string, &end_ptr);

    assert(!(num == 0 && end_ptr == (char *)0xBADBEEF));

    tree_node* num_leaf = create_num(s->tree, num);
    assert(num_leaf != NULL);

    s->index += (size_t)(end_ptr - s->string); // съели число

    return num_leaf;
}

