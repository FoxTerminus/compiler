#include "Intermediate_code_generation.h"
#include <string.h>

int tmp_cnt = 0, label_cnt = 0;
Code code = NULL;

// 模拟 + 运算符的拼接函数
Code concatenate(Code left, Code right)
{
    if (left == NULL)
    {
        return right;
    }
    if (right == NULL)
    {
        return left;
    }

    Code last = left;
    // 找到 left 链表的最后一个节点
    while (last->right != NULL)
    {
        last = last->right;
    }
    while (right->left != NULL)
    {
        right = right->left;
    }
    // 拼接两个链表
    last->right = right;
    right->left = last;

    return left;
}

// 创建一个新的 Code 节点
Code createCode()
{
    Code t = (Code)malloc(sizeof(struct Code_));
    memset(t, 0, sizeof(struct Code_));
    return t;
}

OPRAND createopr()
{
    OPRAND t = (OPRAND)malloc(sizeof(struct OPRAND_));
    memset(t, 0, sizeof(struct OPRAND_));
    return t;
}

OPRAND new_temp()
{
    OPRAND t = createopr();
    t->kind = TEMP_OPRAND;
    t->cnt = tmp_cnt++;
    return t;
}

OPRAND new_label()
{
    OPRAND t = createopr();
    t->kind = LABEL_OPRAND;
    t->cnt = label_cnt++;
    // 新增标签名生成
    snprintf(t->name, sizeof(t->name), "label%d", t->cnt);
    return t;
}

Code create_label_code(OPRAND label)
{
    Code code = createCode();
    code->kind = LABEL_OPCODE;
    code->opr[0] = label;
    return code;
}

Code create_goto_code(OPRAND label)
{
    Code code = createCode();
    code->kind = GOTO_OPCODE;
    code->opr[0] = label;
    return code;
}

//---------------------- 辅助函数：创建操作数 ----------------------//
OPRAND createOpr(enum OPRAND_TYPE kind, char *name)
{
    OPRAND opr = createopr();
    opr->kind = kind;
    if (name)
        strcpy(opr->name, name);
    return opr;
}

int array_size(Type type)
{
    if (type->kind == BASIC)
        return 4;
    else if (type->kind == ARRAY)
        return type->u.array.size * array_size(type->u.array.element);
}

Code translateExp(TreeNode *root, OPRAND place, bool return_addr) // return_addr denotes whether returning the address of array (in lvalue and arg (array))
{
    if (root == NULL)
        return NULL;
    if (root->childCount == 4 && !strcmp(root->children[0]->type_name, "Exp") && !strcmp(root->children[1]->type_name, "LB") && !strcmp(root->children[2]->type_name, "Exp") && !strcmp(root->children[3]->type_name, "RB"))
    {
        // 递归处理左子树（数组基地址，如 a[i] 的基地址）
        OPRAND base = new_temp();
        Code code1 = translateExp(root->children[0], base, 1); // 生成基地址计算代码

        // 处理索引表达式（如 j）
        OPRAND index = new_temp();
        Code code2 = translateExp(root->children[2], index, 1); // 生成索引计算代码

        // 获取数组类型信息
        Type array_type = base->type; // 假设 base 的 type 字段已通过符号表填充

        // 计算元素大小（当前维度单个元素占用的字节数）
        int elem_size = array_size(array_type->u.array.element);

        // 生成索引 * 元素大小的中间代码
        OPRAND elem_size_op = createopr();
        elem_size_op->kind = IMM_OPRAND;
        sprintf(elem_size_op->name, "%d", elem_size); // 将元素大小转为立即数

        OPRAND offset = new_temp();
        Code code3 = createCode();
        code3->kind = MUL_OPCODE;     // 乘法指令
        code3->opr[0] = offset;       // 结果存储到 offset
        code3->opr[1] = index;        // 索引值
        code3->opr[2] = elem_size_op; // 元素大小

        Code code4 = createCode();
        Code code5 = createCode();
        if (return_addr)
        {
            // 生成基地址 + 偏移量的中间代码（最终地址存入 place）
            code4->kind = PLUS_OPCODE; // 加法指令
            code4->opr[0] = place;     // 目标地址
            code4->opr[1] = base;      // 基地址
            code4->opr[2] = offset;    // 计算后的偏移量
        }
        else
        {
            OPRAND final_addr = new_temp();
            code4->kind = PLUS_OPCODE;
            code4->opr[0] = final_addr;
            code4->opr[1] = base;
            code4->opr[2] = offset;

            code5->kind = RIGHT_STAR_OPCODE;
            code5->opr[0] = place;
            code5->opr[1] = final_addr;
        }
        // 设置 place 的类型为当前数组元素的类型（用于后续可能的更高维访问）
        place->type = array_type->u.array.element;

        // 拼接所有中间代码
        Code total_code = concatenate(code1, code2);
        total_code = concatenate(total_code, code3);
        total_code = concatenate(total_code, code4);
        if (!return_addr)
            total_code = concatenate(total_code, code5);
        return total_code;
    }

    else if (root->childCount == 1 && !strcmp(root->children[0]->type_name, "INT"))
    {
        OPRAND src = createopr();
        src->kind = IMM_OPRAND;
        strcpy(src->name, root->children[0]->name);
        //
        Code code1 = createCode();
        code1->kind = ASSIGN_OPCODE;
        code1->opr[0] = place;
        code1->opr[1] = src;
        return code1;
    }
    else if (root->childCount == 1 && !strcmp(root->children[0]->type_name, "ID"))
    {
        SymbolTableNode symbol = getSymbolTableNode(root->children[0]->name, 114514);
        OPRAND src = createopr();
        strcpy(src->name, root->children[0]->name);
        src->type = symbol->type;
        place->type = symbol->type;
        Code code1 = createCode();
        code1->opr[0] = place;
        code1->opr[1] = src;
        if (symbol->type->kind == ARRAY && symbol->is_arg == 0)
        {
            src->kind = ADDR_OPRAND;
            code1->kind = ASSIGN_OPCODE;
        }
        else
        {
            src->kind = VARIABLE_OPRAND;
            code1->kind = ASSIGN_OPCODE;
        }
        return code1;
    }
    else if (root->childCount == 3 && !strcmp(root->children[0]->type_name, "Exp") && !strcmp(root->children[1]->type_name, "ASSIGNOP") && !strcmp(root->children[2]->type_name, "Exp"))
    {
        if (!strcmp(root->children[0]->children[0]->typename, "ID"))
        {
            SymbolTableNode variable = getSymbolTableNode(root->children[0]->children[0]->name, 114514);
            OPRAND variable_OP = createopr();
            variable_OP->kind = VARIABLE_OPRAND;
            strcpy(variable_OP->name, variable->name);

            OPRAND t1 = new_temp();
            Code code1 = translateExp(root->children[2], t1, 0);

            Code code2 = createCode();
            code2->kind = ASSIGN_OPCODE;
            code2->opr[0] = variable_OP;
            code2->opr[1] = t1;
            code1 = concatenate(code1, code2);
            if (place != NULL)
            {
                Code code3 = createCode();
                code3->kind = ASSIGN_OPCODE;
                code3->opr[0] = place;
                code3->opr[1] = variable_OP;
                code1 = concatenate(code1, code3);
            }
            return code1;
        }
        else
        {
            // 处理高维数组赋值（左值为数组元素）
            // 步骤1：递归获取左值的地址（return_addr=1）
            OPRAND left_addr = new_temp();
            Code code_left = translateExp(root->children[0], left_addr, 1); // 强制返回地址

            // 步骤2：递归计算右值的值（return_addr=0）
            OPRAND right_val = new_temp();
            Code code_right = translateExp(root->children[2], right_val, 0);

            // 步骤3：生成存储指令 *left_addr = right_val
            Code code_assign = createCode();
            code_assign->kind = LEFT_STAR_OPCODE; // 假设存在存储指令
            code_assign->opr[0] = left_addr;      // 目标地址
            code_assign->opr[1] = right_val;      // 源值

            // 拼接代码：左值地址计算 + 右值计算 + 存储指令
            Code total_code = concatenate(code_left, code_right);
            total_code = concatenate(total_code, code_assign);

            // 如果 place 需要返回值（如链式赋值 a = b = c），则额外赋值 place = right_val
            if (place != NULL)
            {
                Code code_place = createCode();
                code_place->kind = ASSIGN_OPCODE;
                code_place->opr[0] = place;
                code_place->opr[1] = right_val;
                total_code = concatenate(total_code, code_place);
            }

            return total_code;
        }
    }
    else if (root->childCount == 3 &&
             (!strcmp(root->children[1]->type_name, "PLUS") ||
              !strcmp(root->children[1]->type_name, "MINUS") ||
              !strcmp(root->children[1]->type_name, "STAR") ||
              !strcmp(root->children[1]->type_name, "DIV")))
    {
        // 创建临时变量存储两个操作数
        OPRAND t1 = new_temp();
        OPRAND t2 = new_temp();

        // 递归处理左表达式
        Code code1 = translateExp(root->children[0], t1, 0);
        // 递归处理右表达式
        Code code2 = translateExp(root->children[2], t2, 0);

        // 创建运算指令
        Code code3 = createCode();

        // 设置操作码类型
        if (!strcmp(root->children[1]->type_name, "PLUS"))
        {
            code3->kind = PLUS_OPCODE;
        }
        else if (!strcmp(root->children[1]->type_name, "MINUS"))
        {
            code3->kind = SUB_OPCODE;
        }
        else if (!strcmp(root->children[1]->type_name, "STAR"))
        {
            code3->kind = MUL_OPCODE;
        }
        else if (!strcmp(root->children[1]->type_name, "DIV"))
        {
            code3->kind = DIV_OPCODE;
        }

        // 设置操作数
        code3->opr[0] = place; // 结果存储位置
        code3->opr[1] = t1;    // 左操作数
        code3->opr[2] = t2;    // 右操作数

        // 合并代码
        Code total_code = concatenate(code1, code2);
        total_code = concatenate(total_code, code3);

        // 设置结果类型（假设操作数类型相同）
        if (t1->type)
            place->type = t1->type;

        return total_code;
    }
    // 新增的括号表达式处理分支
    else if (root->childCount == 3 &&
             !strcmp(root->children[0]->type_name, "LP") &&
             !strcmp(root->children[1]->type_name, "Exp") &&
             !strcmp(root->children[2]->type_name, "RP"))
    {
        /* 处理括号表达式：直接递归处理内部表达式 */
        return translateExp(root->children[1], place, return_addr);
    }
    else if (root->childCount == 2 &&
             !strcmp(root->children[0]->type_name, "MINUS") &&
             !strcmp(root->children[1]->type_name, "Exp"))
    {
        // 创建临时变量存储操作数
        OPRAND t1 = new_temp();

        // 递归处理表达式
        Code code1 = translateExp(root->children[1], t1, 0);

        // 创建0立即数操作数
        OPRAND zero = createopr();
        zero->kind = IMM_OPRAND;
        strcpy(zero->name, "0");

        // 创建减法指令
        Code code2 = createCode();
        code2->kind = SUB_OPCODE;
        code2->opr[0] = place; // 结果位置
        code2->opr[1] = zero;  // 左操作数0
        code2->opr[2] = t1;    // 右操作数

        // 合并代码
        Code total_code = concatenate(code1, code2);

        // 继承类型信息
        if (t1->type)
            place->type = t1->type;

        return total_code;
    }
    else if (root->childCount == 3 && strcmp(root->children[1]->type_name, "RELOP") == 0)
    {
        // Exp: Exp RELOP Exp
        OPRAND label_true = new_label();
        OPRAND label_false = new_label();

        // 初始化为0: place := 0
        Code code0 = createCode();
        code0->kind = ASSIGN_OPCODE;
        OPRAND zero = createopr();
        zero->kind = IMM_OPRAND;
        strcpy(zero->name, "0");
        code0->opr[0] = place;
        code0->opr[1] = zero;

        // 生成条件跳转代码
        Code code_cond = translateCond(root, label_true, label_false);

        // label_true: place := 1
        Code code_label_true = createCode();
        code_label_true->kind = LABEL_OPCODE;
        code_label_true->opr[0] = label_true;

        Code code_set_one = createCode();
        OPRAND one = createopr();
        one->kind = IMM_OPRAND;
        strcpy(one->name, "1");
        code_set_one->kind = ASSIGN_OPCODE;
        code_set_one->opr[0] = place;
        code_set_one->opr[1] = one;

        // label_false
        Code code_label_false = createCode();
        code_label_false->kind = LABEL_OPCODE;
        code_label_false->opr[0] = label_false;

        // 拼接所有代码
        Code total_code = concatenate(code0, code_cond);
        total_code = concatenate(total_code, code_label_true);
        total_code = concatenate(total_code, code_set_one);
        total_code = concatenate(total_code, code_label_false);

        return total_code;
    }
    // 处理逻辑非 NOT Exp
    else if (root->childCount == 2 && strcmp(root->children[0]->type_name, "NOT") == 0)
    {
        OPRAND label_true = new_label();
        OPRAND label_false = new_label();

        Code code0 = createCode();
        code0->kind = ASSIGN_OPCODE;
        OPRAND zero = createopr();
        zero->kind = IMM_OPRAND;
        strcpy(zero->name, "0");
        code0->opr[0] = place;
        code0->opr[1] = zero;

        // NOT 逻辑需要交换 label_true 和 label_false
        Code code_cond = translateCond(root, label_false, label_true);

        Code code_label_true = createCode();
        code_label_true->kind = LABEL_OPCODE;
        code_label_true->opr[0] = label_true;

        Code code_set_one = createCode(); // place = 1
        OPRAND one = createopr();
        one->kind = IMM_OPRAND;
        strcpy(one->name, "1");
        code_set_one->opr[0] = place;
        code_set_one->opr[1] = one;

        Code code_label_false = createCode();
        code_label_false->kind = LABEL_OPCODE;
        code_label_false->opr[0] = label_false;

        Code total_code = concatenate(code0, code_cond);
        total_code = concatenate(total_code, code_label_true);
        total_code = concatenate(total_code, code_set_one);
        total_code = concatenate(total_code, code_label_false);

        return total_code;
    }
    // 处理逻辑与 AND 和逻辑或 OR
    else if (root->childCount == 3 &&
             (strcmp(root->children[1]->type_name, "AND") == 0 ||
              strcmp(root->children[1]->type_name, "OR") == 0))
    {
        OPRAND label_true = new_label();
        OPRAND label_false = new_label();

        Code code0 = createCode();
        code0->kind = ASSIGN_OPCODE;
        OPRAND zero = createopr();
        zero->kind = IMM_OPRAND;
        strcpy(zero->name, "0");
        code0->opr[0] = place;
        code0->opr[1] = zero;

        Code code_cond = translateCond(root, label_true, label_false);

        Code code_label_true = createCode();
        code_label_true->kind = LABEL_OPCODE;
        code_label_true->opr[0] = label_true;

        Code code_set_one = createCode();
        OPRAND one = createopr();
        one->kind = IMM_OPRAND;
        strcpy(one->name, "1");
        code_set_one->opr[0] = place;
        code_set_one->opr[1] = one;

        Code code_label_false = createCode();
        code_label_false->kind = LABEL_OPCODE;
        code_label_false->opr[0] = label_false;

        Code total_code = concatenate(code0, code_cond);
        total_code = concatenate(total_code, code_label_true);
        total_code = concatenate(total_code, code_set_one);
        total_code = concatenate(total_code, code_label_false);

        return total_code;
    }
    else if (root->childCount >= 3 && (strcmp(root->children[0]->type_name, "ID") == 0))
    {
        char *func_name = root->children[0]->name;
        SymbolTableNode func_symbol = getSymbolTableNode(func_name, 114514);

        /* 处理内置函数 read() */
        if (strcmp(func_name, "read") == 0)
        {
            Code code = NULL;
            OPRAND target = place;

            // 如果place为NULL则创建临时变量
            if (target == NULL)
            {
                target = new_temp(); // 创建临时变量接收read结果
            }

            code = createCode();
            code->kind = READ_OPCODE;
            code->opr[0] = target; // 结果存入target（可能是place或临时变量）

            return code;
        }

        /* 处理参数列表 */
        OPRAND_LIST arg_list = NULL;
        Code args_code = NULL;
        if (root->childCount == 4)
        {
            args_code = translateArgs(root->children[2], &arg_list);
        }

        /* 处理内置函数 write() */
        if (strcmp(func_name, "write") == 0)
        {
            Code total_code = args_code;
            // 必须生成WRITE指令（与place无关）
            if (arg_list != NULL)
            {
                Code write_code = createCode();
                write_code->kind = WRITE_OPCODE;
                write_code->opr[0] = arg_list->opr;
                total_code = concatenate(total_code, write_code);
            }

            // WRITE的返回值处理（只有当place存在时生成赋值）
            if (place != NULL)
            {
                Code assign_code = createCode();
                assign_code->kind = ASSIGN_OPCODE;
                assign_code->opr[0] = place;
                assign_code->opr[1] = createOpr(IMM_OPRAND, "#0");
                total_code = concatenate(total_code, assign_code);
            }
            return total_code;
        }

        /* 普通函数调用处理 */
        Code total_code = args_code;

        // 生成ARG指令（与place无关）
        OPRAND_NODE *current = arg_list;
        while (current != NULL)
        {
            Code arg_code = createCode();
            arg_code->kind = ARG_OPCODE;
            arg_code->opr[0] = current->opr;
            total_code = concatenate(total_code, arg_code);
            current = current->next;
        }

        // 处理CALL指令的目标位置
        OPRAND call_target = place;
        if (call_target == NULL)
        {
            call_target = new_temp(); // 创建临时变量存储返回值
        }

        // 生成CALL指令（必须存储返回值）
        Code call_code = createCode();
        call_code->kind = CALL_OPCODE;
        call_code->opr[0] = call_target;
        call_code->opr[1] = createOpr(FUNCTION_OPRAND, func_name);
        total_code = concatenate(total_code, call_code);

        return total_code;
    }
}

Code translateCond(TreeNode *root, OPRAND label_true, OPRAND label_false)
{
    if (root == NULL)
        return NULL;
    // 处理关系运算 Exp RELOP Exp
    if (root->childCount == 3 && strcmp(root->children[1]->type_name, "RELOP") == 0)
    {
        OPRAND t1 = new_temp();
        OPRAND t2 = new_temp();
        Code code1 = translateExp(root->children[0], t1, 0);
        Code code2 = translateExp(root->children[2], t2, 0);

        // 创建IF指令（四个参数）
        Code code3 = createCode();
        code3->kind = IF_OPCODE;
        code3->opr[0] = t1;                                               // 左操作数
        code3->opr[1] = createOpr(RELOP_OPRAND, root->children[1]->name); // RELOP
        code3->opr[2] = t2;                                               // 右操作数
        code3->opr[3] = label_true;                                       // 跳转目标

        // 生成GOTO label_false
        Code code_goto = createCode();
        code_goto->kind = GOTO_OPCODE;
        code_goto->opr[0] = label_false;

        return concatenate(concatenate(code1, code2), concatenate(code3, code_goto));
    }
    else if (root->childCount == 3 && strcmp(root->children[0]->type_name, "LP") == 0)
    {
        // 递归处理括号内的表达式，忽略括号本身
        return translateCond(root->children[1], label_true, label_false);
    }
    // 处理逻辑非 NOT Exp
    else if (root->childCount == 2 && strcmp(root->children[0]->type_name, "NOT") == 0)
    {
        // 交换true/false标签
        return translateCond(root->children[1], label_false, label_true);
    }
    // 处理逻辑与 AND
    else if (root->childCount == 3 && strcmp(root->children[1]->type_name, "AND") == 0)
    {
        OPRAND label_mid = new_label(); // 中间标签，用于连接两个条件

        // 处理左条件：为真则跳转到中间标签继续检查右条件，为假直接跳转到false
        Code code_left = translateCond(root->children[0], label_mid, label_false);

        // 生成中间标签代码
        Code code_label = create_label_code(label_mid);

        // 处理右条件：使用原始的true/false标签
        Code code_right = translateCond(root->children[2], label_true, label_false);

        // 拼接代码：左条件代码 + 中间标签 + 右条件代码
        return concatenate(concatenate(code_left, code_label), code_right);
    }
    // 处理逻辑或 OR
    else if (root->childCount == 3 && strcmp(root->children[1]->type_name, "OR") == 0)
    {
        OPRAND label_mid = new_label(); // 中间标签，用于连接两个条件

        // 处理左条件：为真则跳转到true，为假则跳转到中间标签继续检查右条件
        Code code_left = translateCond(root->children[0], label_true, label_mid);

        // 生成中间标签代码
        Code code_label = create_label_code(label_mid);

        // 处理右条件：使用原始的true/false标签
        Code code_right = translateCond(root->children[2], label_true, label_false);

        // 拼接代码：左条件代码 + 中间标签 + 右条件代码
        return concatenate(concatenate(code_left, code_label), code_right);
    }
    // 处理其他条件表达式（如直接判断Exp是否为真）
    else
    {
        OPRAND t1 = new_temp();
        Code code1 = translateExp(root, t1, 0); // 计算表达式的值

        // 创建比较0的条件（t1 != 0）
        OPRAND zero = createOpr(IMM_OPRAND, "0");

        // 生成IF指令（四个参数）
        Code code2 = createCode();
        code2->kind = IF_OPCODE;
        code2->opr[0] = t1;                            // 左操作数
        code2->opr[1] = createOpr(RELOP_OPRAND, "!="); // RELOP
        code2->opr[2] = zero;                          // 右操作数
        code2->opr[3] = label_true;                    // 跳转目标

        // 生成GOTO label_false
        Code code_goto = createCode();
        code_goto->kind = GOTO_OPCODE;
        code_goto->opr[0] = label_false;

        // 拼接代码：表达式计算 + IF指令 + GOTO
        return concatenate(code1, concatenate(code2, code_goto));
    }
}

Code translateStmt(TreeNode *Stmt)
{
    if (Stmt == NULL)
        return NULL;
    TreeNode *child = Stmt->children[0];
    if (Stmt->childCount == 2)
    {
        // Exp SEMI
        return translateExp(child, NULL, 0); // place=NULL表示不需要返回值
    }
    else if (Stmt->childCount == 1)
    {
        // CompSt（需要递归处理复合语句）
        return translateCompSt(child);
    }

    // RETURN语句
    if (Stmt->childCount == 3 && strcmp(Stmt->children[0]->type_name, "RETURN") == 0)
    {
        OPRAND t1 = new_temp();
        Code code1 = translateExp(Stmt->children[1], t1, 0); // 计算返回值
        Code code2 = createCode();
        code2->kind = RETURN_OPCODE;
        code2->opr[0] = t1; // 设置返回值操作数
        return concatenate(code1, code2);
    }

    // IF语句（不带ELSE）
    if (Stmt->childCount == 5 && strcmp(Stmt->children[0]->type_name, "IF") == 0)
    {
        OPRAND label1 = new_label();
        OPRAND label2 = new_label();

        // 生成条件跳转代码
        Code code_cond = translateCond(Stmt->children[2], label1, label2);
        // 翻译then部分
        Code code_then = translateStmt(Stmt->children[4]);

        // 拼接代码：条件跳转 + then代码 + 标签
        Code total = concatenate(code_cond, create_label_code(label1));
        total = concatenate(total, code_then);
        total = concatenate(total, create_label_code(label2));
        return total;
    }

    // IF-ELSE语句
    if (Stmt->childCount == 7 && strcmp(Stmt->children[0]->type_name, "IF") == 0)
    {
        OPRAND label_true = new_label();
        OPRAND label_false = new_label();
        OPRAND label_end = new_label();

        // 生成条件跳转代码
        Code code_cond = translateCond(Stmt->children[2], label_true, label_false);
        // 翻译then和else部分
        Code code_then = translateStmt(Stmt->children[4]);
        Code code_else = translateStmt(Stmt->children[6]);

        // 拼接代码
        Code total = concatenate(code_cond, create_label_code(label_true));
        total = concatenate(total, code_then);
        total = concatenate(total, create_goto_code(label_end));
        total = concatenate(total, create_label_code(label_false));
        total = concatenate(total, code_else);
        total = concatenate(total, create_label_code(label_end));
        return total;
    }

    // WHILE循环
    if (Stmt->childCount == 5 && strcmp(Stmt->children[0]->type_name, "WHILE") == 0)
    {
        OPRAND label_loop = new_label();
        OPRAND label_body = new_label();
        OPRAND label_end = new_label();

        // 循环开始标签
        Code code_loop_label = create_label_code(label_loop);
        // 条件判断
        Code code_cond = translateCond(Stmt->children[2], label_body, label_end);
        // 循环体
        Code code_body = translateStmt(Stmt->children[4]);

        // 拼接代码
        Code total = concatenate(code_loop_label, code_cond);
        total = concatenate(total, create_label_code(label_body));
        total = concatenate(total, code_body);
        total = concatenate(total, create_goto_code(label_loop)); // 跳回循环条件
        total = concatenate(total, create_label_code(label_end));
        return total;
    }

    // 其他未处理的情况
    fprintf(stderr, "Unhandled statement type\n");
    return NULL;
}

Code translateArgs(TreeNode *args, OPRAND_LIST *arg_list)
{
    if (args == NULL)
        return NULL;

    Code total_code = NULL;

    // Case 1: Args → Exp
    if (args->childCount == 1 && strcmp(args->children[0]->type_name, "Exp") == 0)
    {
        OPRAND t1 = new_temp();
        Code code1 = translateExp(args->children[0], t1, 0);

        // 将临时变量插入参数列表头部（保证顺序正确）
        OPRAND_NODE *new_node = (OPRAND_NODE *)malloc(sizeof(OPRAND_NODE));
        new_node->opr = t1;
        new_node->next = *arg_list;
        *arg_list = new_node;

        return code1;
    }

    // Case 2: Args → Exp COMMA Args
    else if (args->childCount == 3 &&
             strcmp(args->children[0]->type_name, "Exp") == 0 &&
             strcmp(args->children[1]->type_name, "COMMA") == 0)
    {
        // 处理当前Exp
        OPRAND t1 = new_temp();
        Code code1 = translateExp(args->children[0], t1, 0);

        // 将临时变量插入参数列表头部
        OPRAND_NODE *new_node = (OPRAND_NODE *)malloc(sizeof(OPRAND_NODE));
        new_node->opr = t1;
        new_node->next = *arg_list;
        *arg_list = new_node;

        // 递归处理后续Args
        Code code2 = translateArgs(args->children[2], arg_list);

        // 拼接代码
        return concatenate(code1, code2);
    }

    // 错误处理
    fprintf(stderr, "Invalid Args node structure\n");
    return NULL;
}

//---------------------- 复合语句 CompSt 的翻译 ----------------------//
Code translateCompSt(TreeNode *compSt)
{
    // CompSt → LC DefList StmtList RC
    if (compSt == NULL)
        return NULL;
    Code code = NULL;

    // 1. 处理局部变量声明 DefList (children[1])

    if (!strcmp(compSt->children[1]->typename, "DefList"))
    {
        Code defListCode = translateDefList(compSt->children[1]);
        code = concatenate(code, defListCode);
        if (!strcmp(compSt->children[2]->typename, "StmtList"))
        {
            Code stmtListCode = translateStmtList(compSt->children[2]);
            code = concatenate(code, stmtListCode);
        }
    }
    else if (!strcmp(compSt->children[1]->typename, "StmtList"))
    {
        Code stmtListCode = translateStmtList(compSt->children[1]);
        code = concatenate(code, stmtListCode);
    }
    return code;
}

//---------------------- DefList 的递归处理 ----------------------//
Code translateDefList(TreeNode *defList)
{

    // DefList → Def DefList | NULL
    if (defList == NULL || defList->childCount == 0)
        return NULL;

    // 处理当前 Def
    Code code1 = translateDef(defList->children[0]);
    // 递归处理后续 DefList
    Code code2 = translateDefList(defList->children[1]);

    return concatenate(code1, code2);
}

//---------------------- 单个 Def 的翻译 ----------------------//
Code translateDef(TreeNode *def)
{
    if (def == NULL)
        return NULL;
    // Def → Specifier DecList SEMI
    if (def->childCount < 3)
        return NULL;

    // 处理 DecList (children[1])
    return translateDecList(def->children[1]);
}

//---------------------- DecList 的递归处理 ----------------------//
Code translateDecList(TreeNode *decList)
{
    if (decList == NULL)
        return NULL;
    // DecList → Dec COMMA DecList | Dec
    if (decList == NULL || decList->childCount == 0)
        return NULL;

    Code total = NULL;

    // 处理当前 Dec
    Code code1 = translateDec(decList->children[0]);

    // 如果有逗号，递归处理后续 DecList
    if (decList->childCount > 1 && strcmp(decList->children[1]->type_name, "COMMA") == 0)
    {
        Code code2 = translateDecList(decList->children[2]);
        code1 = concatenate(code1, code2);
    }

    return concatenate(total, code1);
}

//---------------------- 单个 Dec 的翻译（含初始化） ----------------------//
Code translateDec(TreeNode *dec)
{
    if (dec == NULL)
        return NULL;
    // Dec → VarDec | VarDec ASSIGNOP Exp
    if (dec->childCount < 1)
        return NULL;

    Code total = NULL;

    // 处理变量声明 VarDec
    TreeNode *varDec = dec->children[0];
    while (strcmp(varDec->children[0]->type_name, "ID"))
        varDec = varDec->children[0];
    SymbolTableNode symbol = getSymbolTableNode(varDec->children[0]->name, 114514);

    // 生成 DEC 指令
    Code decCode = createCode();
    decCode->kind = DEC_OPCODE;
    decCode->opr[0] = createOpr(VARIABLE_OPRAND, symbol->name); // 变量名
    char *str = (char *)malloc(32 * sizeof(char));
    sprintf(str, "%d", array_size(symbol->type));
    decCode->opr[1] = createOpr(IMM_OPRAND, str); // 内存大小
    total = concatenate(total, decCode);

    // 处理初始化（如果有）
    if (dec->childCount > 1 && strcmp(dec->children[1]->type_name, "ASSIGNOP") == 0)
    {
        OPRAND t1 = new_temp();
        Code expCode = translateExp(dec->children[2], t1, 0); // 计算初始值

        // 生成赋值指令 *var = t1
        Code assignCode = createCode();
        assignCode->kind = ASSIGN_OPCODE;
        assignCode->opr[0] = decCode->opr[0]; // 变量地址
        assignCode->opr[1] = t1;              // 初始值

        total = concatenate(total, expCode);
        total = concatenate(total, assignCode);
    }

    return total;
}

//---------------------- StmtList 的递归处理 ----------------------//
Code translateStmtList(TreeNode *stmtList)
{
    // StmtList → Stmt StmtList | NULL
    if (stmtList == NULL || stmtList->childCount == 0)
        return NULL;

    // 处理当前 Stmt
    Code code1 = translateStmt(stmtList->children[0]);
    // 递归处理后续 StmtList
    Code code2 = translateStmtList(stmtList->children[1]);

    return concatenate(code1, code2);
}

Code translateParamDec(TreeNode *paramDec)
{
    if (paramDec == NULL)
        return NULL;
    TreeNode *VarDec = paramDec->children[1];
    while (strcmp(VarDec->children[0]->type_name, "ID"))
        VarDec = VarDec->children[0];
    SymbolTableNode param = getSymbolTableNode(VarDec->children[0]->name, 114514);
    Code paramCode = createCode();
    paramCode->kind = PARAM_OPCODE;
    paramCode->opr[0] = createOpr(VARIABLE_OPRAND, param->name);
    return paramCode;
}

Code translateExtDef(TreeNode *root)
{
    if (root == NULL)
        return NULL;
    if (root->childCount < 1)
        return NULL;

    // Specifier FunDec CompSt → 函数定义
    if (root->childCount == 3 && strcmp(root->children[2]->type_name, "CompSt") == 0)
    {
        // 生成函数声明代码
        Code funcCode = createCode();
        funcCode->kind = FUNC_OPCODE;
        funcCode->opr[0] = createOpr(FUNCTION_OPRAND, root->children[1]->children[0]->name);

        // 处理参数列表（生成PARAM指令）
        Code paramCode = NULL;
        if (root->children[1]->childCount == 4)
        { // ID LP VarList RP
            paramCode = translateVarList(root->children[1]->children[2]);
        }

        // 处理函数体
        Code compstCode = translateCompSt(root->children[2]);

        return concatenate(concatenate(funcCode, paramCode), compstCode);
    }
    // 其他情况（如结构体定义）暂时忽略
    return NULL;
}

// 处理全局变量列表
Code translateExtDeclist(TreeNode *extDeclist)
{
    if (extDeclist == NULL)
        return NULL;

    Code total = NULL;
    TreeNode *varDec = extDeclist->children[0];

    // 生成DEC指令
    SymbolTableNode symbol = getSymbolTableNode(varDec->children[0]->name, 114514);
    Code decCode = createCode();
    decCode->kind = DEC_OPCODE;
    decCode->opr[0] = createOpr(VARIABLE_OPRAND, symbol->name);
    char *str = (char *)malloc(32 * sizeof(char));
    sprintf(str, "%d", array_size(symbol->type));
    decCode->opr[1] = createOpr(IMM_OPRAND, str); // 内存大小
    total = concatenate(total, decCode);

    // 处理逗号分隔的变量
    if (extDeclist->childCount > 1)
    {
        Code moreCode = translateExtDeclist(extDeclist->children[2]);
        total = concatenate(total, moreCode);
    }

    return total;
}

// 处理函数参数列表（VarList）
Code translateVarList(TreeNode *varList)
{
    if (varList == NULL)
        return NULL;

    // 处理当前ParamDec
    Code code = translateParamDec(varList->children[0]);

    // 递归处理后续参数
    if (varList->childCount > 1)
    {
        Code moreCode = translateVarList(varList->children[2]);
        code = concatenate(code, moreCode);
    }

    return code;
}

Code translateExtDefList(TreeNode *root)
{
    if (root == NULL || root->childCount == 0)
        return NULL;
    Code code1 = translateExtDef(root->children[0]);
    Code code2 = translateExtDefList(root->children[1]);
    return concatenate(code1, code2);
}

Code translateProgram(TreeNode *root)
{
    return translateExtDefList(root->children[0]);
}

//---------------------- 中间代码生成入口函数 ----------------------//
void Intermediate_code_generation(TreeNode *root,char *name)
{
    code = (Code)malloc(sizeof(struct Code_));
    code = translateProgram(root); // 生成中间代码链表
    // printCode(code, name);                    // 按格式输出中间代码
}

//---------------------- 中间代码格式化输出函数 ----------------------//
void printCode(Code code, char *argv) {
    // 打开输出文件
    FILE *fp = fopen(argv, "w");
    if (!fp) {
        fprintf(stderr, "Error: Cannot open output file %s\n", argv);
        return;
    }

    // 遍历中间代码链表
    while (code != NULL) {
        switch (code->kind) {
        case LABEL_OPCODE:
            fprintf(fp, "LABEL %s :\n", code->opr[0]->name);
            break;

        case FUNC_OPCODE:
            fprintf(fp, "FUNCTION %s :\n", code->opr[0]->name);
            break;

        case ASSIGN_OPCODE:
            fprintf(fp, "%s := %s\n",
                    getOperandName(code->opr[0]),
                    getOperandName(code->opr[1]));
            break;

        case PLUS_OPCODE:
            fprintf(fp, "%s := %s + %s\n",
                    getOperandName(code->opr[0]),
                    getOperandName(code->opr[1]),
                    getOperandName(code->opr[2]));
            break;

        case SUB_OPCODE:
            fprintf(fp, "%s := %s - %s\n",
                    getOperandName(code->opr[0]),
                    getOperandName(code->opr[1]),
                    getOperandName(code->opr[2]));
            break;

        case MUL_OPCODE:
            fprintf(fp, "%s := %s * %s\n",
                    getOperandName(code->opr[0]),
                    getOperandName(code->opr[1]),
                    getOperandName(code->opr[2]));
            break;

        case DIV_OPCODE:
            fprintf(fp, "%s := %s / %s\n",
                    getOperandName(code->opr[0]),
                    getOperandName(code->opr[1]),
                    getOperandName(code->opr[2]));
            break;

        case RIGHT_ADDR_OPCODE:
            fprintf(fp, "%s := &%s\n",
                    getOperandName(code->opr[0]),
                    getOperandName(code->opr[1]));
            break;

        case RIGHT_STAR_OPCODE:
            fprintf(fp, "%s := *%s\n",
                    getOperandName(code->opr[0]),
                    getOperandName(code->opr[1]));
            break;

        case LEFT_STAR_OPCODE:
            fprintf(fp, "*%s := %s\n",
                    getOperandName(code->opr[0]),
                    getOperandName(code->opr[1]));
            break;

        case GOTO_OPCODE:
            fprintf(fp, "GOTO %s\n", code->opr[0]->name);
            break;

        case IF_OPCODE:
            fprintf(fp, "IF %s %s %s GOTO %s\n",
                    getOperandName(code->opr[0]),
                    code->opr[1]->name,
                    getOperandName(code->opr[2]),
                    getOperandName(code->opr[3]));
            break;

        case RETURN_OPCODE:
            fprintf(fp, "RETURN %s\n", getOperandName(code->opr[0]));
            break;

        case DEC_OPCODE:
            fprintf(fp, "DEC %s %s\n",
                    getOperandName(code->opr[0]),
                    code->opr[1]->name);
            break;

        case ARG_OPCODE:
            fprintf(fp, "ARG %s\n", getOperandName(code->opr[0]));
            break;

        case CALL_OPCODE:
            fprintf(fp, "%s := CALL %s\n",
                    getOperandName(code->opr[0]),
                    code->opr[1]->name);
            break;

        case PARAM_OPCODE:
            fprintf(fp, "PARAM %s\n", getOperandName(code->opr[0]));
            break;

        case READ_OPCODE:
            fprintf(fp, "READ %s\n", getOperandName(code->opr[0]));
            break;

        case WRITE_OPCODE:
            fprintf(fp, "WRITE %s\n", getOperandName(code->opr[0]));
            break;

        default:
            // 保留错误输出到stderr
            fprintf(stderr, "Unknown opcode type\n");
        }
        code = code->right;
    }

    // 关闭文件
    fclose(fp);
}

//---------------------- 操作数字符串格式化函数 ----------------------//
const char *getOperandName(OPRAND opr)
{
#define BUFFER_COUNT 4 // 使用4个缓冲区轮换避免覆盖
    static char buffers[BUFFER_COUNT][64];
    static int index = 0;

    if (opr == NULL)
        return "NULL";

    char *buffer = buffers[index];
    index = (index + 1) % BUFFER_COUNT;    // 轮换缓冲区
    memset(buffer, 0, sizeof(buffers[0])); // 清空当前缓冲区

    switch (opr->kind)
    {
    case IMM_OPRAND: // 立即数（如 #5）
        snprintf(buffer, sizeof(buffers[0]), "#%s", opr->name);
        break;

    case VARIABLE_OPRAND: // 变量名（如 global）
        snprintf(buffer, sizeof(buffers[0]), "%s", opr->name);
        break;

    case TEMP_OPRAND: // 临时变量（如 t1）
        snprintf(buffer, sizeof(buffers[0]), "t%d", opr->cnt);
        break;

    case LABEL_OPRAND: // 标签（如 label1）
        snprintf(buffer, sizeof(buffers[0]), "label%d", opr->cnt);
        break;

    case ADDR_OPRAND: // 地址（如 &a）
        snprintf(buffer, sizeof(buffers[0]), "&%s", opr->name);
        break;

    default:
        snprintf(buffer, sizeof(buffers[0]), "unknown");
    }
    return buffer;
}