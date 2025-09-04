#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "symboltable.h"
#include "tree.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// 每个函数对应相应类型名节点的分析过程

void SemanticAnalyze(TreeNode* root);

void Program(TreeNode* root);

void ExtDefList(TreeNode* root);

void ExtDef(TreeNode* root);

Type Specifier(TreeNode* root);

void ExtDecList(TreeNode* root, Type type);

void FunDec(TreeNode* root, Type type, DomainStack domain);

void CompSt(TreeNode* root, Type type, DomainStack domain);

FieldList VarDec(TreeNode* root, Type type);

FieldList StructDef(TreeNode* root, char* name);

FieldList StructDec(TreeNode* root, Type type);

FieldList VarList(TreeNode* root, DomainStack domain);

FieldList ParamDec(TreeNode* root);

void CompSt(TreeNode* root, Type type, DomainStack domain);

void DefList(TreeNode* root, DomainStack domain);

void StmtList(TreeNode* root, DomainStack domain, Type type);

void Stmt(TreeNode* root, DomainStack domain, Type type);

Type Exp(TreeNode* root);

void Def(TreeNode* root, DomainStack domain);

void DecList(TreeNode* root, DomainStack domain, Type type);

void Dec(TreeNode* root, DomainStack domain, Type type);

int Args(TreeNode* root, FieldList parameters);

extern int se_error;
#endif
