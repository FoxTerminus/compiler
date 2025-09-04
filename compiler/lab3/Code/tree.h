#ifndef TREE_H
#define TREE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define typename type_name

// 定义多叉树节点结构体
typedef struct TreeNode {
    char* typename; // 节点类型名
    char* name;     // 节点名称
    int is_terminal; // 是否是终结符（1 表示是，0 表示否）
    struct TreeNode* parent; // 父节点指针
    struct TreeNode* children[10]; // 子节点列表（最多 10 个子节点）
    int childCount; // 当前子节点数量
    int line;
} TreeNode;

extern TreeNode* root;

// 创建一个新节点
TreeNode* createNode(const char* typename, const char* name, int is_terminal, int line);
// 建立父子关系
void addChild(TreeNode* parent, TreeNode* child);
// 获取子节点
TreeNode* getChild(TreeNode* root, int childNum);
// 遍历输出（先自己，再从左到右的儿子）
void traverse(TreeNode* root,int dep);
// 释放节点及其子树的内存
void freeTree(TreeNode* root);

#endif
