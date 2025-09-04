#include "symboltable.h"
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>

DomainStack_ hash_table[TABLESIZE] = {NULL};
DomainStack_ struct_table[TABLESIZE] = {NULL};
DomainStack domain_head = NULL;

// 散列函数
unsigned int hash_pjw(char *name) {
    unsigned int val = 0, i;
    for (; *name; ++name) {
        val = (val << 2) + *name;
        if ((i = val & ~TABLESIZE)) {
            val = (val ^ (i >> 12)) & TABLESIZE;
        }
    }
    return val;
}

// 初始化符号表
DomainStack initDomainStack() {
    domain_head = (DomainStack)malloc(sizeof(struct DomainStack_));
    domain_head->headSymbolNode = NULL;
    domain_head->nextDomain = NULL;
    return domain_head;
}

// 初始化符号表节点
SymbolTableNode initSymbolTableNode(char *name, Type type, int isDefined, int depth) {
    SymbolTableNode symbolTableNode = (SymbolTableNode)malloc(sizeof(struct SymbolTableNode_));
    symbolTableNode->name = (char *)malloc(strlen(name) + 1);
    strcpy(symbolTableNode->name, name);
    symbolTableNode->type = type;
    symbolTableNode->isDefined = isDefined;
    symbolTableNode->depth = depth;
    return symbolTableNode;
}

// 插入符号表节点
void insertSymbolTableNode(SymbolTableNode symbolTableNode, DomainStack domain) {
    // 插入符号表
    int idx = hash_pjw(symbolTableNode->name);
    SymbolTableNode cur = hash_table[idx].headSymbolNode;
    symbolTableNode->nxtHashNode = cur;
    hash_table[idx].headSymbolNode = symbolTableNode;

    // 插入作用域
    cur = domain->headSymbolNode;
    if (cur == NULL) {
        domain->headSymbolNode = symbolTableNode;
    }
    else {
        while (cur->nxtDomainNode != NULL) {
            cur = cur->nxtDomainNode;
        }
        cur->nxtDomainNode = symbolTableNode;
    }
    return;
}

// 查找符号表节点
SymbolTableNode getSymbolTableNode(char* name, int depth) {
    int idx = hash_pjw(name);
    SymbolTableNode cur = hash_table[idx].headSymbolNode;
    while (cur != NULL) {
        if (!strcmp(cur->name, name) && (depth >= cur->depth)) {
            return cur;
        }
        cur = cur->nxtHashNode;
    }
    return cur;
}

// 进入作用域
DomainStack enterDomain() {
    DomainStack ret = (DomainStack)malloc(sizeof(struct DomainStack_));
    ret->nextDomain = NULL;
    ret->headSymbolNode = NULL;
    DomainStack cur = domain_head;
    if (cur == NULL) {
        domain_head = ret;
    }
    else {
        while (cur->nextDomain != NULL) {
            cur = cur->nextDomain;
        }
        cur->nextDomain = ret;
    }
    return ret;
}

// 退出作用域
void exitDomain() {
    DomainStack cur = domain_head;
    if (cur == NULL) {
        return;
    }
    while (cur->nextDomain != NULL) {
        cur = cur->nextDomain;
    }
    SymbolTableNode del = cur->headSymbolNode;
    while (del != NULL) {
        if ((del->type == NULL) || (del->type->kind == BASIC) || (del->type->kind == ARRAY)) {
            del->depth = -1;
            del->isDefined = 0;
        }
        del = del->nxtDomainNode;
    }
    cur = NULL;
    return;
}

// 插入结构体节点
int insertStruct(char* name, Type type) {
    int idx = hash_pjw(name);
    SymbolTableNode tmp = (SymbolTableNode)malloc(sizeof(struct SymbolTableNode_));
    tmp->name = (char *)malloc(strlen(name) + 1);
    strcpy(tmp->name, name);
    tmp->type = type;
    if (struct_table[idx].headSymbolNode == NULL) {
        tmp->nxtHashNode = NULL;
        struct_table[idx].headSymbolNode = tmp;
    }
    else {
        SymbolTableNode checker = struct_table[idx].headSymbolNode;
        while (checker != NULL) {
            if (strcmp(checker->name, name) == 0) {
                free(tmp);
                return 1;
            }
            checker = checker->nxtHashNode;
        }
        tmp->nxtHashNode = struct_table[idx].headSymbolNode;
        struct_table[idx].headSymbolNode = tmp;
    }
    return 0;
}

// 查找结构体节点
SymbolTableNode getStruct(char* name) {
    int idx = hash_pjw(name);
    SymbolTableNode cur = struct_table[idx].headSymbolNode;
    while (cur != NULL) {
        if (strcmp(cur->name, name) == 0) {
            return cur;
        }
        cur = cur->nxtHashNode;
    }
    return cur;
}

// 检查类型等价
bool typeEq(Type type1, Type type2) {
    // 如果两个类型指针相同，直接返回true
    if (type1 == type2) {
        return true;
    }
    
    // 如果其中一个为NULL，返回false
    if (type1 == NULL || type2 == NULL) {
        return false;
    }
    
    // 类型种类不同，直接返回false
    if (type1->kind != type2->kind) {
        return false;
    }
    
    // 根据不同类型进行判断
    switch (type1->kind) {
        case BASIC:
            // 基本类型比较basic值
            return type1->u.basic == type2->u.basic;
            
        case ARRAY:
            // 数组类型比较元素类型（不比较大小）
            return typeEq(type1->u.array.element, type2->u.array.element);
            
        case STRUCTURE:
            // 结构体类型采用名等价，比较结构体名字
            // 注意匿名结构体有隐藏的唯一名字
            if (type1->u.structure.name == NULL || type2->u.structure.name == NULL) {
                // 如果有匿名结构体，比较指针（隐藏名字的实现方式）
                return type1->u.structure.name == type2->u.structure.name;
            }
            return strcmp(type1->u.structure.name, type2->u.structure.name) == 0;
            
        case FUNCTION:
            // 函数类型比较参数个数、参数类型和返回类型
            if (type1->u.function.paraNum != type2->u.function.paraNum) {
                return false;
            }
            
            // 比较返回类型
            if (!typeEq(type1->u.function.returnType, type2->u.function.returnType)) {
                return false;
            }
            
            // 比较参数列表
            FieldList param1 = type1->u.function.parameters;
            FieldList param2 = type2->u.function.parameters;
            
            while (param1 != NULL && param2 != NULL) {
                if (!typeEq(param1->type, param2->type)) {
                    return false;
                }
                param1 = param1->nextFieldList;
                param2 = param2->nextFieldList;
            }
            
            // 如果参数列表长度不一致
            if (param1 != NULL || param2 != NULL) {
                return false;
            }
            
            return true;
            
        default:
            return false;
    }
}

// 打印语义错误
void printSemanticError(enum SemanticError errortype, int line) {
    printf("Error type %d at Line %d: Semantic Error.\n", errortype + 1, line);
}
