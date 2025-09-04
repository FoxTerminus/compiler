#ifndef SYMBOLTABLE_H
#define SYMBOLTABLE_H
#define TABLESIZE 0x3fff

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

typedef struct Type_ *Type;
typedef struct FieldList_ *FieldList;
typedef struct SymbolTableNode_ *SymbolTableNode;
typedef struct DomainStack_ *DomainStack;

// 定义变量类型结构体
typedef struct Type_ {
    enum {
        BASIC,
        ARRAY,
        STRUCTURE,
        FUNCTION
    } kind;
    union {
        int basic; // 基本类型（0表示int，1表示float）
        struct {
            Type element; // 元素类型
            int size; // 数组大小
        } array; // 数组类型信息
        struct {
            char* name; // 结构体名
            FieldList structures; // 结构体域
        } structure; // 结构体类型信息
        struct {
            int paraNum; // 参数个数
            FieldList parameters; // 参数列表
            Type returnType; // 返回值类型
        } function;
    } u;
} Type_;

typedef struct FieldList_ {
    char* name; // 域的名字
    Type type; // 域的类型
    FieldList nextFieldList; // 下一个域
    bool is_arg;
} FieldList_;

typedef struct SymbolTableNode_ {
    char* name; // 符号名
    Type type;  // 符号类型
    bool isDefined; // 是否已定义
    bool is_arg;
    int depth; // 作用域深度
    SymbolTableNode nxtHashNode; // 下一个哈希节点
    SymbolTableNode nxtDomainNode; // 下一个作用域节点
} SymbolTableNode_;

typedef struct DomainStack_ {
    SymbolTableNode headSymbolNode; // 作用域栈头指针
    DomainStack nextDomain; // 下一个作用域栈
} DomainStack_;

typedef enum SemanticError {
    Undefined_Variable,
    Undefined_Function,
    Redefined_Variable_Name,
    Redefined_Function,
    AssignOP_Type_Dismatch,
    Leftside_Rvalue_Error,
    Operand_Type_Dismatch,
    Return_Type_Dismatch,
    Func_Call_Parameter_Dismatch,
    Operate_Others_As_Array,
    Operate_Basic_As_Func,
    Array_Float_Index,
    Operate_Others_As_Struct,
    Undefined_Field,
    Redefined_Field,
    Redefined_Field_Name,
    Undefined_Struct
} SemanticError; // 语义错误类型枚举

// 散列函数
unsigned int hash_pjw(char* name);
// 初始化作用域栈
DomainStack initDomainStack();
// 初始化符号表节点
SymbolTableNode initSymbolTableNode(char* name, Type type, int isDefined, int depth, int is_arg);
// 插入符号表节点
void insertSymbolTableNode(SymbolTableNode symbolTableNode, DomainStack domain);
// 查找符号表节点
SymbolTableNode getSymbolTableNode(char* name, int depth);
// 进入作用域
DomainStack enterDomain();
// 退出作用域
void exitDomain();
// 删除符号表节点
void deleteNode(char* name, int depth, DomainStack domain);
// 插入结构体节点
int insertStruct(char* name, Type type);
// 查找结构体节点
SymbolTableNode getStruct(char* name);
// 检查类型等价
bool typeEq(Type t1, Type t2);
// 打印语义错误
void printSemanticError(enum SemanticError errortype, int line);
//
void printSymbolTable();
void printType(Type type, int indent);
extern DomainStack domain_head;
#endif
