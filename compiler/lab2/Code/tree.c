#include "tree.h"
#include <string.h>
#include <stdlib.h>

// 创建一个新节点
TreeNode *createNode(const char *typename, const char *name, int is_terminal, int line)
{
    TreeNode *node = (TreeNode *)malloc(sizeof(TreeNode));

    // 复制 typename
    int len_typename = strlen(typename);
    node->typename = (char *)malloc(len_typename + 1);
    strcpy(node->typename, typename);
    node->line = line;
    // 复制 name
    int len_name = strlen(name);
    node->name = (char *)malloc(len_name + 1);
    strcpy(node->name, name);

    node->is_terminal = is_terminal;
    node->parent = NULL;  // 初始化父节点为 NULL
    node->childCount = 0; // 初始化子节点数量为 0
    for (int i = 0; i < 10; i++)
    {
        node->children[i] = NULL; // 初始化子节点列表为 NULL
    }

    return node;
}

// 建立父子关系
void addChild(TreeNode *parent, TreeNode *child)
{
    if (!parent || !child)
    {
        printf("节点不存在！\n");
        return;
    }
    if (parent->childCount >= 10)
    {
        printf("子节点数已达上限！\n");
        return;
    }
    parent->children[parent->childCount] = child; // 将子节点添加到父节点的子节点列表中
    child->parent = parent;                       // 设置子节点的父节点
    parent->childCount++;                         // 更新子节点数量
}

// 获取子节点
TreeNode* getChild(TreeNode* root, int childNum) {
    if (root == NULL || childNum + 1 > root->childCount) { // 处理特殊情况
        return NULL;
    }

    return root->children[childNum];
}

// 遍历输出（先自己，再从左到右的儿子）
void traverse(TreeNode *root, int dep)
{
    if (!root)
        return; // 如果节点为空，直接返回
    for (int i = 0; i < dep; i++)
        printf("  ");
    if (!strcmp(root->typename, "ID"))
        printf("%s: %s", root->typename, root->name);
    else if (!strcmp(root->typename, "TYPE"))
        printf("%s: %s", root->typename, root->name);
    else if (!strcmp(root->typename, "INT")){
    	char *p; 
    	printf("%s: %d", root->typename, (int)strtol(root->name,&p,0)); // TOBE IMPLEMENTED
    }
        
    else if (!strcmp(root->typename, "FLOAT")){
    	char *p; 
    	printf("%s: %lf", root->typename, strtod(root->name,&p));
    }
    else
        printf("%s", root->typename); // 输出当前节点的信息
    if (!root->is_terminal)
        printf(" (%d)",root->line);
    printf("\n");
    for (int i = 0; i < root->childCount; i++)
    {
        traverse(root->children[i], dep + 1); // 递归遍历子节点
    }
}

// 释放节点及其子树的内存
void freeTree(TreeNode *root)
{
    if (root == NULL)
        return;
    for (int i = 0; i < root->childCount; i++)
    {
        freeTree(root->children[i]); // 递归释放子节点
    }
    free(root->typename); // 释放 typename
    free(root->name);     // 释放 name
    free(root);           // 释放节点本身
}

