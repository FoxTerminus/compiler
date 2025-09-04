#ifndef INTER_CODE_H
#define INTER_CODE_H
#include "symboltable.h"
#include "tree.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>




enum OPRAND_TYPE{
    BLANK_OPRAND, VARIABLE_OPRAND, IMM_OPRAND,TEMP_OPRAND, LABEL_OPRAND, FUNCTION_OPRAND, ADDR_OPRAND, RELOP_OPRAND
};

struct OPRAND_{
    enum OPRAND_TYPE kind;
    Type type;//类型,only useful when OPRAND is an array,in our task, there's no more struct!
    bool is_addr;//区分是值还是地址 
    char name[50]; //INT的值or函数名或者变量名
    int cnt;//如果它是temp或者label，它的编号
};
typedef struct OPRAND_* OPRAND;

// 参数链表节点（用于维护参数顺序）
typedef struct OprandNode {
    OPRAND opr;
    struct OprandNode *next;
} OPRAND_NODE;
typedef OPRAND_NODE* OPRAND_LIST;

struct Code_ {
    enum {
        BLANK_OPCODE, LABEL_OPCODE, FUNC_OPCODE, ASSIGN_OPCODE, PLUS_OPCODE, SUB_OPCODE, MUL_OPCODE, DIV_OPCODE, RIGHT_ADDR_OPCODE,RIGHT_STAR_OPCODE,LEFT_STAR_OPCODE, GOTO_OPCODE,IF_OPCODE, RETURN_OPCODE, DEC_OPCODE, ARG_OPCODE, CALL_OPCODE, PARAM_OPCODE,READ_OPCODE, WRITE_OPCODE
    } kind;

    // 前一条和后一条指令
    OPRAND opr[5];
    struct Code_* left;
    struct Code_* right;
};
typedef struct Code_* Code;

void Intermediate_code_generation(TreeNode* root,char* name);
void printCode(Code code,char* name);
const char* getOperandName(OPRAND opr);
Code translateProgram(TreeNode* root);
Code translateExtDefList(TreeNode* root);
Code translateExtDef(TreeNode* root);
Code translateExtDeclist(TreeNode* extDeclist);
Code translateVarList(TreeNode* varList);
Code translateParamDec(TreeNode* paramDec);

// 表达式和语句翻译
Code translateExp(TreeNode *root, OPRAND place, bool return_addr);
Code translateCond(TreeNode *root, OPRAND label_true, OPRAND label_false);
Code translateStmt(TreeNode *Stmt);
Code translateCompSt(TreeNode *compSt);
Code translateArgs(TreeNode *args, OPRAND_LIST *arg_list);

// 声明和定义处理
Code translateDefList(TreeNode *defList);
Code translateDef(TreeNode *def);
Code translateDecList(TreeNode *decList);
Code translateDec(TreeNode *dec);
Code translateStmtList(TreeNode *stmtList);

// 辅助函数
Code concatenate(Code left, Code right);
Code createCode();
OPRAND createopr();
OPRAND new_temp();
OPRAND new_label();
Code create_label_code(OPRAND label);
Code create_goto_code(OPRAND label);
OPRAND createOpr(enum OPRAND_TYPE kind, char *name);
int array_size(Type type);
#endif
