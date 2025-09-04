// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
// #include "Intermediate_code_generation.h"
// #include <assert.h>
// #include "semantic.h"
// // 辅助函数：创建语法树节点
// TreeNode *root;
// int has_error = 0;
// extern int yyparse(void);
// extern void yyrestart(FILE *);
// void printOperand(OPRAND opr)
// {
//     if (!opr)
//         return;
//     switch (opr->kind)
//     {
//     case TEMP_OPRAND:
//         printf("t%d", opr->cnt);
//         break;
//     case LABEL_OPRAND:
//         printf("label%d", opr->cnt);
//         break;
//     case IMM_OPRAND:
//         printf("#%s", opr->name);
//         break;
//     case VARIABLE_OPRAND:
//         printf("%s", opr->name);
//         break;

//     case ADDR_OPRAND:
//         printf("&%s", opr->name);
//         break;
//     default:
//         printf("UNKNOWN_OPRAND");
//     }
// }

// // 递归打印代码链表
// void printCode(Code code, int depth)
// {
//     if (!code)
//         return;
//     // 优先打印左侧代码（代码链表的头）
//     // if (code->left) {

//     //     printCode(code->left, depth);
//     // }

//     // 打印当前代码
//     switch (code->kind)
//     {
//     case ASSIGN_OPCODE:
//         printOperand(code->opr[0]);
//         printf(" := ");
//         printOperand(code->opr[1]);
//         break;
//     case PLUS_OPCODE:
//         printOperand(code->opr[0]);
//         printf(" := ");
//         printOperand(code->opr[1]);
//         printf(" + ");
//         printOperand(code->opr[2]);
//         break;
//     case MUL_OPCODE:
//         printOperand(code->opr[0]);
//         printf(" := ");
//         printOperand(code->opr[1]);
//         printf(" * ");
//         printOperand(code->opr[2]);
//         break;
//     case LEFT_STAR_OPCODE: // 存储指令
//         printf("*");
//         printOperand(code->opr[0]);
//         printf(" := ");
//         printOperand(code->opr[1]);
//         break;
//     case RIGHT_STAR_OPCODE: // 加载指令
//         printOperand(code->opr[0]);
//         printf(" := *");
//         printOperand(code->opr[1]);
//         break;
//     default:
//         printf("UNKNOWN_OPCODE");
//     }
//     printf("\n");

//     // 继续打印右侧代码
//     if (code->right)
//     {
//         printCode(code->right, depth);
//     }
// }
// // int main() {
// //     enterDomain();
// //     // 初始化符号表（模拟数组a和变量b）
// //     // 假设a是int[3][4]的二维数组
// //     Type array_type = (Type)malloc(sizeof(struct Type_));
// //     array_type->kind = ARRAY;
// //     array_type->u.array.size = 3;
// //     array_type->u.array.element = (Type)malloc(sizeof(struct Type_));
// //     array_type->u.array.element->kind = ARRAY;
// //     array_type->u.array.element->u.array.size = 4;
// //     array_type->u.array.element->u.array.element = (Type)malloc(sizeof(struct Type_));
// //     array_type->u.array.element->u.array.element->kind = BASIC;
// //     array_type->u.array.element->u.array.element->u.basic = 0; // 假设0是int

// //     // 将a和b插入符号表
// //     SymbolTableNode a_node = initSymbolTableNode("a", array_type, 1, 0, 0);
// //     SymbolTableNode b_node = initSymbolTableNode("b", array_type->u.array.element->u.array.element, 1, 0, 0);

// //     insertSymbolTableNode(a_node, domain_head);
// //     insertSymbolTableNode(b_node, domain_head);

// //     // 构建测试语法树
// //     TreeNode* testTree = buildTestTree();
// //     traverse(testTree,0);
// //     printSymbolTable();
// //     // 生成中间代码
// //     OPRAND dummy_place = new_temp(); // 不需要实际使用place时可以传临时变量

// //     Code generated_code = translateExp(testTree, dummy_place, 0);

// //     // 打印生成的中间代码
// //     printf("==== Generated Intermediate Code ====\n");
// //     printCode(generated_code, 0);

// //     return 0;
// // }

// int main(int argc, char **argv)
// {
//     // 检查命令行参数数量，如果小于等于1个参数，说明没有提供文件名，程序退出
//     if (argc <= 1)
//     {
//         return 1;
//     }

//     // 尝试以只读模式打开命令行参数指定文件
//     FILE *f = fopen(argv[1], "r");
//     if (!f)
//     {
//         // 打开文件失败
//         perror(argv[1]);
//         return 1;
//     }

//     // 调用yyrestart函数，将输入流设置为打开的文件
//     yyrestart(f);

//     // 调用yyparse函数进行解析
//     yyparse();
//     // 无报错则正常输出
//     if (!has_error)
//     {
//         traverse(root->children[0]->children[1]->children[2]->children[2]->children[0]->children[0], 0);
//         SemanticAnalyze(root);
//         printSymbolTable();
//     }
//     OPRAND dummy_place = new_temp(); // 不需要实际使用place时可以传临时变量

//     Code generated_code = translateExp(root->children[0]->children[1]->children[0]->children[2], NULL, 0);

//     // 打印生成的中间代码
//     printf("==== Generated Intermediate Code ====\n");
//     printCode(generated_code, 0);

//     // 关闭文件
//     fclose(f);

//     return 0;
// }
