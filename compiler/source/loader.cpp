// #include <stdio.h>
// #include <stdlib.h>
// #include "macro_helper.h"
// #include "str_expr.h"
// #include "loader.h"
//
// node_t* load()
// {
//     stream_t* expr = get_expr();
//
//     node_t* root = expr_to_tree(expr);
//
//     stream_delete(expr);
//     return root;
// }
//
// stream_t* get_expr()
// {
//     stream_t* expr = stream_new();
//
//     printf("Enter expression...\n");
//     int c = 0;
//     size_t cnt = 0;
//     while ((c = getc(stdin)) != '\n')
//     {
//         expr->buff.pushback((char)c);
//         cnt++;
//     }
//     if (cnt == 0)
//     {
//         ERRMSG("Empty expression!");
//     }
//     expr->buff.pushback('\0');
//
//     return expr;
// }
//
