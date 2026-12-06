#define dL            differ(ptr_on_tree,    ptr_on_orig_root->left)
#define dR            differ(ptr_on_tree,    ptr_on_orig_root->right)
#define cL            copy_tree(ptr_on_tree, ptr_on_orig_root->left)
#define cR            copy_tree(ptr_on_tree, ptr_on_orig_root->right)
#define PLUS_(a, b)   make_op(ptr_on_tree,   PLUS,  a, b)
#define MINUS_(a, b)  make_op(ptr_on_tree,   MINUS, a, b)
#define MUL_(a, b)    make_op(ptr_on_tree,   MUL,   a, b)
#define DIV_(a, b)    make_op(ptr_on_tree,   DIV,   a, b)
#define POW_(a, b)    make_op(ptr_on_tree,   POW,   a, b)

tree_node* differ(tree* ptr_on_tree, tree_node* ptr_on_orig_root);
tree_node* copy_tree(tree* ptr_on_tree, tree_node* ptr_on_node);
tree_node* make_op(tree* ptr_on_tree, operation op, tree_node* left, tree_node* right);