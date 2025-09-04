#include "semantic.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int se_error = 0;
int curDepth = 0;
DomainStack table = NULL;

void predefineBuiltinFunctions() {
    // 初始化全局作用域
    DomainStack global_scope = initDomainStack();

    // 定义read函数的类型（int read()）
    Type read_type = (Type)malloc(sizeof(struct Type_));
    read_type->kind = FUNCTION;
    read_type->u.function.returnType = (Type)malloc(sizeof(struct Type_));
    read_type->u.function.returnType->kind = BASIC;
    read_type->u.function.returnType->u.basic = 0; // 0表示int类型
    read_type->u.function.paraNum = 0;
    read_type->u.function.parameters = NULL;

    // 创建read符号节点并插入全局作用域
    SymbolTableNode read_node = initSymbolTableNode("read", read_type, 1, 0, 0);
    insertSymbolTableNode(read_node, global_scope);

    // 定义write函数的类型（void write(int)）
    Type write_type = (Type)malloc(sizeof(struct Type_));
    write_type->kind = FUNCTION;
    write_type->u.function.returnType = (Type)malloc(sizeof(struct Type_));
    write_type->u.function.returnType->kind = BASIC;
    write_type->u.function.returnType->u.basic = 0; // 0表示int类型
    
    // 构建参数列表
    FieldList param = (FieldList)malloc(sizeof(struct FieldList_));
    param->name = "pppppp";
    param->type = (Type)malloc(sizeof(struct Type_));
    param->type->kind = BASIC;
    param->type->u.basic = 0; // int类型参数
    param->nextFieldList = NULL;

    write_type->u.function.paraNum = 1;
    write_type->u.function.parameters = param;

    // 创建write符号节点并插入全局作用域
    SymbolTableNode write_node = initSymbolTableNode("write", write_type, 1, 0, 0);
    insertSymbolTableNode(write_node, global_scope);
}

void SemanticAnalyze(TreeNode* root) {
	if (root == NULL) {
		return;
	}
    predefineBuiltinFunctions();
    // printf("Semantic Analyze...\n");
	
	curDepth = 0;
	Program(root);

    // printf("Semantic Analyze Done!\n");
}

void Program(TreeNode* root) {
	/*
		Program -> ExtDefList
	*/

    // printf("Program...\n");

	table = initDomainStack();
	ExtDefList(root->children[0]);

    // printf("Program Done!\n");
}

void ExtDefList(TreeNode *root) {
	/*
		ExtDefList -> ExtDef ExtDefList
		| (empty)
	*/

    // printf("ExtDefList...\n");

	TreeNode* node0 = getChild(root, 0);
	TreeNode* node1 = getChild(root, 1);
	
	ExtDef(node0);
	
	if (node1 != NULL) {
		ExtDefList(node1);
	}

    // printf("ExtDefList Done!\n");
}

void ExtDef(TreeNode *root) {
	/*
		ExtDef -> Specifier ExtDecList SEMI
		| Specifier SEMI
		| Specifier FunDec CompSt
	*/

    // printf("ExtDef...\n");

	TreeNode* node0 = getChild(root, 0);
	TreeNode* node1 = getChild(root, 1);
	TreeNode* node2 = getChild(root, 2);
	Type type = NULL;
	
	if (node0 != NULL) {
		type = Specifier(node0);
	}

	if ((node1 != NULL) && (node2 != NULL)) {
		if (!strcmp(node1->typename, "ExtDecList")) { // ExtDef -> Specifier ExtDecList SEMI
			ExtDecList(node1, type);
		}
		else {
            // ExtDef -> Specifier FunDec CompSt
			TreeNode* funNode = node1;
			DomainStack domain = enterDomain();
			FunDec(funNode, type, domain);
			curDepth++;
			TreeNode* compNode = node2;
			CompSt(compNode, type, domain);
			curDepth--;
			exitDomain();
		}
	}

    // printf("ExtDef Done!\n");
}

void ExtDecList(TreeNode *root, Type type) {
	/*
		ExtDecList -> VarDec
		| VarDec COMMA ExtDecList
	*/

    // printf("ExtDecList...\n");

	FieldList f = VarDec(getChild(root, 0), type);
	SymbolTableNode local = getSymbolTableNode(f->name, curDepth);
	
	if ((local != NULL) && (local->depth == curDepth)) {
		printSemanticError(Redefined_Variable_Name, root->line);
	}
	
	SymbolTableNode insert = initSymbolTableNode(f->name, f->type, 1, curDepth,0);
	insertSymbolTableNode(insert, table);

	TreeNode* node1 = getChild(root, 1);
	TreeNode* node2 = getChild(root, 2);
	if ((node1 != NULL) && (node2 != NULL)) {
		ExtDecList(node2, type);
	}

    // printf("ExtDecList Done!\n");
}

Type Specifier(TreeNode* root) {
	/*
		Specifier -> TYPE
		| StructSpecifier
		StructSpecifier -> STRUCT OptTag LC DefList RC
		| STRUCT Tag
		OptTag -> ID
		| (empty)
		Tag -> ID
	*/

    // printf("Specifier...\n");

	Type type = (Type)malloc(sizeof(struct Type_));
	TreeNode* node0 = getChild(root, 0);

	if (!strcmp(node0->typename, "TYPE")) {
		type->kind = BASIC;
		if (!strcmp(node0->name, "int")) {
			type->u.basic = 0;
		}
		else if (!strcmp(node0->name, "float")) {
			type->u.basic = 1;
		}
	}
	else if (!strcmp(node0->typename, "StructSpecifier")) {
		type->kind = STRUCTURE;
		TreeNode* node01 = getChild(node0, 1);
		if (!strcmp(node01->typename, "OptTag")) {
			TreeNode* node010 = getChild(node01, 0);
			if ((node010 != NULL) && !strcmp(node010->typename, "ID")) {
				if (getSymbolTableNode(node010->name, curDepth) != NULL) {
					printSemanticError(Redefined_Field_Name, node010->line);
					return NULL;
				}
				else {
                    type->u.structure.name = (char *)malloc(strlen(node010->name) + 1);
					strcpy(type->u.structure.name, node010->name);
				}
                TreeNode* node03 = getChild(node0, 3);
                if (strcmp(node03->typename, "DefList")) {
                    type->u.structure.structures = NULL;
                }
                else {
                    TreeNode* tmpNode = node03;
                    FieldList result = NULL;
                    FieldList currentFiled = NULL;
                    while (1) {
                        TreeNode* tmpNode0 = getChild(tmpNode, 0);
                        if (tmpNode0 == NULL) {
                            break;
                        }
                        FieldList tmpField = StructDef(tmpNode0, node010->name);
                        if (result == NULL) {
                            result = tmpField;
                            currentFiled = result;
                        }
                        else {
                            currentFiled->nextFieldList = tmpField;
                            currentFiled = currentFiled->nextFieldList;
                        }
                        tmpNode = getChild(tmpNode, 1);
                        if (tmpNode == NULL) {
                            break;
                        }
                    }
                    type->u.structure.structures = result;
                }
                insertSymbolTableNode(initSymbolTableNode(node010->name, type, 1, curDepth,0), table);
            }
        } else if (!strcmp(node01->typename, "Tag")) {
            TreeNode* node010 = getChild(node01, 0);
            char* nodeName = node010->name;
            SymbolTableNode tmpNode = getSymbolTableNode(nodeName, curDepth);
            if (tmpNode == NULL) {
                printSemanticError(Undefined_Struct, node010->line);
                return NULL;
            }
            else if ((tmpNode->type == NULL) || (tmpNode->type->kind != STRUCTURE)) {
                printSemanticError(Undefined_Struct, node010->line);
                return NULL;
            }
            else {
                return tmpNode->type;
            }
        } else if (!strcmp(node01->typename, "LC")) {
            char *structName = (char *)malloc(32 + 1);
            type->u.structure.name = (char *)malloc(strlen(structName) + 1);
            strcpy(type->u.structure.name, structName);
            TreeNode* node02 = getChild(node0, 2);
            if (strcmp(node02->typename, "DefList"))
                type->u.structure.structures = NULL;
            else
            {
                TreeNode* tmpNode = node02;
                FieldList result = NULL;
                FieldList currentFiled = NULL;
                while (1)
                {
                    TreeNode* tmpNode0 = getChild(tmpNode, 0);
                    if (tmpNode0 == NULL)
                        break;
                    FieldList tmpField = StructDef(tmpNode0, structName);
                    if (result == NULL)
                    {
                        result = tmpField;
                        currentFiled = result;
                    }
                    else
                    {
                        currentFiled->nextFieldList = tmpField;
                        currentFiled = currentFiled->nextFieldList;
                    }
                    tmpNode = getChild(tmpNode, 1);
                    if (tmpNode == NULL)
                        break;
                }
                type->u.structure.structures = result;
            }
        }
    }
    return type;
}

FieldList VarDec(TreeNode* root, Type type) {
    /*
        VarDec -> ID
        | VarDec LB INT RB
    */

    // printf("VarDec...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);
    FieldList field = (FieldList)malloc(sizeof(struct FieldList_));
    field->is_arg=0;
    if (node0 == NULL) {
        return NULL;
    }

    if (!strcmp(node0->typename, "ID")) {
        field->name = (char *)malloc(strlen(node0->name) + 1);
        strcpy(field->name, node0->name);
        field->type = type;
        field->nextFieldList = NULL;
    }
    else if (!strcmp(node0->typename, "VarDec")) {
        FieldList tmpField = VarDec(node0, type);
        int layers = 0;
        TreeNode* dec = node0;
        while ((dec != NULL) && (dec->children[0] != NULL)) {
            layers++;
            dec = getChild(dec, 0);
        }
        field->name = (char *)malloc(strlen(tmpField->name) + 1);
        strcpy(field->name, tmpField->name);
        Type_ **typeList = (Type_ **)malloc(sizeof(struct Type_ **) * (layers + 2));
            layers--;
            int top = layers;
            while ((node0 != NULL) && (node0->children[0] != NULL)) {
                Type tmpType = (Type)malloc(sizeof(struct Type_));
                TreeNode* tmpNode = node0->parent->children[2];
                tmpType->kind = ARRAY;
                tmpType->u.array.size = strtol(tmpNode->name, NULL, 0);
                typeList[layers] = tmpType;
                layers--;
                node0 = node0->children[0];
            }
            typeList[top]->u.array.element = type;
            Type tmpType1 = typeList[0];
            Type tmpType2 = tmpType1;
            for (int i = 1; i <= top; i++)
            {
                tmpType2->u.array.element = typeList[i];
                tmpType2 = tmpType2->u.array.element;
            }
            field->type = tmpType1;
    }
    return field;
}

void FunDec(TreeNode *root, Type type, DomainStack domain) {
    /*
        FunDec -> ID LP VarList RP
        | ID LP RP
    */

    // printf("FunDec...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node2 = getChild(root, 2);
    SymbolTableNode stNode = getSymbolTableNode(node0->name, curDepth);

    Type funcType = (Type)malloc(sizeof(struct Type_));
    if (!strcmp(node2->typename, "VarList")) {
        curDepth++;
        FieldList field = VarList(node2, domain);
        curDepth--;
        funcType->u.function.paraNum = 0;
        funcType->u.function.parameters = field;
        while (field != NULL) {
            funcType->u.function.paraNum++;
            field = field->nextFieldList;
        }
    }
    else {
        funcType->u.function.paraNum = 0;
        funcType->u.function.parameters = NULL;
    }
    funcType->kind = FUNCTION;
    funcType->u.function.returnType = type;
    if ((stNode != NULL) && (stNode->type->kind == FUNCTION)) {
        assert(stNode->isDefined == 1);
        printSemanticError(Redefined_Function, root->line);
        return;
    }

    SymbolTableNode insert = initSymbolTableNode(node0->name, funcType, 1, curDepth,0);
    insertSymbolTableNode(insert, domain);

    // printf("Function %s defined.\n", node0->name);
}

FieldList VarList(TreeNode *root, DomainStack domain) {
    /*
        VarList -> ParamDec COMMA VarList
        | ParamDec
    */

    // printf("VarList...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* tmpNode = root;
    FieldList field = ParamDec(node0);
    SymbolTableNode stNode = getSymbolTableNode(field->name, 0);
    if ((stNode != NULL) && (stNode->depth == 0) && (stNode->type != NULL) && (stNode->type->kind == STRUCTURE)) {
        printSemanticError(Redefined_Variable_Name, root->line);
    }
    SymbolTableNode symbolTableNode = initSymbolTableNode(field->name, field->type, 1, curDepth,1);
    insertSymbolTableNode(symbolTableNode, domain);
    FieldList f = field;
    while (1)
    {
        if (getChild(tmpNode, 1) == NULL) {
            break;
        }
        tmpNode = getChild(tmpNode, 2);
        FieldList param = ParamDec(getChild(tmpNode, 0));
        SymbolTableNode tmpStNode = getSymbolTableNode(param->name, 0);
        if ((tmpStNode != NULL) && (tmpStNode->depth == 0) && (tmpStNode->type != NULL) && (tmpStNode->type->kind == STRUCTURE)) {
            printSemanticError(Redefined_Variable_Name, root->line);
        }
        symbolTableNode = initSymbolTableNode(param->name, param->type, 1, curDepth, 1);
        insertSymbolTableNode(symbolTableNode, domain);
        f->nextFieldList = param;
        f = f->nextFieldList;
    }
    f->nextFieldList = NULL;
    return field;
}

FieldList ParamDec(TreeNode *root) {
    /*
        ParamDec -> Specifier VarDec
    */

    // printf("ParamDec...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);

    if ((node0 == NULL) || (node1 == NULL)) {
        return NULL;
    }
    Type type = Specifier(node0);
    FieldList field = VarDec(node1, type);
    field->is_arg=1;
    return field;
}

void CompSt(TreeNode *root, Type type, DomainStack domain) {
    /*
        CompSt -> LC DefList StmtList RC
    */

    // printf("CompSt...\n");

    TreeNode* node1 = getChild(root, 1);
    TreeNode* node2 = getChild(root, 2);

    if (!strcmp(node1->typename, "DefList")) {
        DefList(node1, domain);
        if (!strcmp(node2->typename, "StmtList")) {
            StmtList(node2, domain, type);
        }
    }
    else if (!strcmp(node1->typename, "StmtList")) {
        StmtList(node1, domain, type);
    }

    // printf("CompSt Done!\n");
}

void StmtList(TreeNode *root, DomainStack domain, Type type) {
    /*
        StmtList -> Stmt StmtList
        | (empty)
    */

    // printf("StmtList...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);

    if (node0 != NULL) {
        Stmt(node0, domain, type);
        if (node1 != NULL) {
            StmtList(node1, domain, type);
        }
    }

    // printf("StmtList Done!\n");
}

void Stmt(TreeNode *root, DomainStack domain, Type type) {
    /*
        Stmt -> Exp SEMI
        | CompSt
        | RETURN Exp SEMI
        | IF LP Exp RP Stmt
        | IF LP Exp RP Stmt ELSE Stmt
        | WHILE LP Exp RP Stmt
    */

    // printf("Stmt...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);
    TreeNode* node2 = getChild(root, 2);
    TreeNode* node3 = getChild(root, 3);
    TreeNode* node4 = getChild(root, 4);
    TreeNode* node5 = getChild(root, 5);
    TreeNode* node6 = getChild(root, 6);

    if (node0 == NULL) {
        return;
    }
    if (!strcmp(node0->typename, "Exp")) {
        // Exp SEMI
        Exp(node0);
    }
    else if (!strcmp(node0->typename, "CompSt")) {
        // CompSt
        curDepth++;
        DomainStack newDomain = enterDomain();
        CompSt(node0, type, newDomain);
        exitDomain();
        curDepth--;
    }
    else if (!strcmp(node0->typename, "RETURN")) {
        // RETURN Exp SEMI
        Type returnType = Exp(node1);
        if (returnType == NULL) {
            return;
        }
        if (!typeEq(returnType, type)) {
            printSemanticError(Return_Type_Dismatch, root->line);
        }
    }
    else if (!strcmp(node0->typename, "IF")) {
        Type ifType = Exp(node2);
        if (ifType != NULL) {
            if ((ifType->kind != BASIC) || (ifType->u.basic != 0)) {
                printSemanticError(Operand_Type_Dismatch, root->line);
            }
        }
        // IF LP Exp RP Stmt
        Stmt(node4, domain, type);
        // IF LP Exp RP Stmt ELSE Stmt
        if (node5 != NULL) {
            Stmt(node6, domain, type);
        }
    }
    else if (!strcmp(node0->typename, "WHILE")) {
        // WHILE LP Exp RP Stmt
        Type whileType = Exp(node2);
        if (whileType != NULL) {
            if ((whileType->kind != BASIC) || (whileType->u.basic != 0)) {
                printSemanticError(Operand_Type_Dismatch, root->line);
            }
        }
        Stmt(node4, domain, type);
    }

    // printf("Stmt Done!\n");
}

void DefList(TreeNode *root, DomainStack domain) {
    /*
        DefList -> Def DefList
        | (empty)
    */

    // printf("DefList...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);

    if (node0 != NULL) {
        Def(node0, domain);
        if (node1 != NULL) {
            DefList(node1, domain);
        }
    }

    // printf("DefList Done!\n");
}

void Def(TreeNode *root, DomainStack domain) {
    /*
        Def -> Specifier DecList SEMI
    */

    // printf("Def...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);

    if ((node0 != NULL) && (node1 != NULL)) {
        Type type = Specifier(node0);
        DecList(node1, domain, type);
    }

    // printf("Def Done!\n");
}

void DecList(TreeNode *root, DomainStack domain, Type type) {
    /*
        DecList -> Dec COMMA DecList
        | Dec
    */

    // printf("DecList...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);
    TreeNode* node2 = getChild(root, 2);

    if (node0 != NULL) {
        Dec(node0, domain, type);
        if ((node1 != NULL) && (node2 != NULL)) {
            // DecList -> Dec COMMA DecList
            DecList(node2, domain, type);
        }
    }

    // printf("DecList Done!\n");
}

void Dec(TreeNode *root, DomainStack domain, Type type) {
    /*
        Dec -> VarDec
        | VarDec ASSIGNOP Exp
    */

    // printf("Dec...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);
    TreeNode* node2 = getChild(root, 2);

    if (node0 != NULL) {
        FieldList field = VarDec(node0, type);
        SymbolTableNode local = getSymbolTableNode(field->name, curDepth);
        if ((local != NULL) && ((local->depth == curDepth) || ((local->depth < curDepth) && (local->type != NULL) && (local->type->kind == STRUCTURE)))) {
            printSemanticError(Redefined_Variable_Name, root->line);
        }
        SymbolTableNode insert = initSymbolTableNode(field->name, field->type, 1, curDepth,0);
        // printf("%d\n",type->kind);
        insertSymbolTableNode(insert, domain);
        if ((node1 != NULL) && (node2 != NULL)) {
            // VarDec ASSIGNOP Exp
            Type expType = Exp(node2);
            if (expType == NULL) {
                return;
            }
            if (!typeEq(expType, type)) {
                printSemanticError(AssignOP_Type_Dismatch, root->line);
            }
        }
    }

    // printf("Dec Done!\n");
}

Type Exp(TreeNode *root) {
    /*
        Exp -> Exp ASSIGNOP Exp
        | Exp AND Exp
        | Exp OR Exp
        | Exp RELOP Exp
        | Exp PLUS Exp
        | Exp MINUS Exp
        | Exp STAR Exp
        | Exp DIV Exp
        | LP Exp RP
        | MINUS Exp
        | NOT Exp
        | ID LP Args RP
        | ID LP RP
        | Exp LB Exp RB
        | Exp DOT ID
        | ID
        | INT
        | FLOAT
    */

    // printf("Exp...\n");

    if (root == NULL) {
        return NULL;
    }

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);
    TreeNode* node2 = getChild(root, 2);
    TreeNode* node3 = getChild(root, 3);

    if (node0 == NULL) {
        return NULL;
    }

    if (!strcmp(node0->typename, "Exp")) {
        if (!strcmp(node1->typename, "ASSIGNOP")) {
            // Exp ASSIGNOP Exp
            //printf("ASSIGNOP: %s\n", node1->name);
            TreeNode* node00 = getChild(node0, 0);
            TreeNode* node01 = getChild(node0, 1);
            TreeNode* node02 = getChild(node0, 2);
            TreeNode* node03 = getChild(node0, 3);
            if ((node01 == NULL) && strcmp(node00->typename, "ID")) {
                printSemanticError(Leftside_Rvalue_Error, root->line);
                return NULL;
            }
            if (node01 != NULL) {
                if (node02 != NULL) {
                    if (node03 == NULL) {
                        if (strcmp(node00->typename, "Exp") || strcmp(node01->typename, "DOT") || strcmp(node02->typename, "ID")) {
                            printSemanticError(Leftside_Rvalue_Error, root->line);
                            return NULL;
                        }
                    }
                    else if (strcmp(node00->typename, "Exp") || strcmp(node01->typename, "LB") || strcmp(node02->typename, "Exp") || strcmp(node03->typename, "RB")) {
                        printSemanticError(Leftside_Rvalue_Error, root->line);
                        return NULL;
                    }
                }
                else {
                    printSemanticError(Leftside_Rvalue_Error, root->line);
                    return NULL;
                }
            }
            Type typeLeft = Exp(node0);
            Type typeRight = Exp(node2);
            if (!typeEq(typeLeft, typeRight))
            {
                printSemanticError(AssignOP_Type_Dismatch, root->line);
                return NULL;
            }
            return typeLeft;
        }
        else if (!strcmp(node1->typename, "AND") || !strcmp(node1->typename, "OR") || !strcmp(node1->typename, "RELOP") || !strcmp(node1->typename, "PLUS") || !strcmp(node1->typename, "MINUS") || !strcmp(node1->typename, "STAR") || !strcmp(node1->typename, "DIV")) {
            Type type1 = Exp(node0);
            Type type2 = Exp(node2);
            if ((type1 == NULL) || (type2 == NULL)) {
                return NULL;
            }
            else if (type1->u.basic == type2->u.basic) {
                return type1;
            }
            else
            {
                printSemanticError(Operand_Type_Dismatch, root->line);
                return NULL;
            }
        }
        else if (!strcmp(node1->typename, "LB")) { // Exp -> Exp LB Exp RB
            Type type1 = Exp(node0);
            if (type1 == NULL) {
                return NULL;
            }
            if (type1->kind != ARRAY) {
                printSemanticError(Operate_Others_As_Array, root->line);
                return NULL;
            }
            Type type2 = Exp(node2);
            if (type2 == NULL) {
                return NULL;
            }
            if ((type2->kind != BASIC) || (type2->u.basic != 0)) {
                printSemanticError(Array_Float_Index, root->line);
                return NULL;
            }
            return type1->u.array.element;
        }
        else if (!strcmp(node1->typename, "DOT")) { // Exp -> Exp DOT ID
            Type type1 = Exp(node0);
            if (type1 == NULL) {
                return NULL;
            }
            if (type1->kind != STRUCTURE) {
                printSemanticError(Operate_Others_As_Struct, root->line);
                return NULL;
            }
            FieldList field = type1->u.structure.structures;
            while (field != NULL) {
                if (!strcmp(field->name, node2->name)) {
                    return field->type;
                }
                field = field->nextFieldList;
            }
            printSemanticError(Undefined_Field, root->line);
            return NULL;
        }
    }
    else if (node1 == NULL) {
        if (!strcmp(node0->typename, "ID")) { // ID
            //printf("ID: %s\n", node0->name);
            SymbolTableNode stNode = getSymbolTableNode(node0->name, curDepth);
            if ((stNode != NULL) && (stNode->depth == curDepth)) {
                return stNode->type;
            }
            else if ((stNode == NULL) || (stNode->type->kind == FUNCTION) || (stNode->type->kind == STRUCTURE)) {
                printSemanticError(Undefined_Variable, root->line);
                return NULL;
            }
            else {
                return stNode->type;
            }
        }
        else if (!strcmp(node0->typename, "INT")) { // INT
            Type type = (Type)malloc(sizeof(struct Type_));
            type->kind = BASIC;
            type->u.basic = 0;
            return type;
        }
        else if (!strcmp(node0->typename, "FLOAT")) { // FLOAT
            Type type = (Type)malloc(sizeof(struct Type_));
            type->kind = BASIC;
            type->u.basic = 1;
            return type;
        }
    }
    else if (!strcmp(node0->typename, "LP")) { // LP Exp RP
        return Exp(node1);
    }
    else if (!strcmp(node0->typename, "MINUS")) { // MINUS Exp
        Type type = Exp(node1);
        if (type == NULL) {
            return NULL;
        }
        if (type->kind != BASIC) {
            printSemanticError(Operand_Type_Dismatch, root->line);
            return NULL;
        }
        return type;
    }
    else if (!strcmp(node1->name, "NOT")) { // NOT Exp
        Type type = Exp(node2);
        if (type == NULL) {
            return NULL;
        }
        if ((type->kind != BASIC) || (type->u.basic != 0)) {
            printSemanticError(Operand_Type_Dismatch, root->line);
            return NULL;
        }
        return type;
    }
    else if (!strcmp(node0->typename, "ID")) {
        SymbolTableNode stNode = getSymbolTableNode(node0->name, curDepth);
        if (stNode == NULL) {
            printSemanticError(Undefined_Function, root->line);
            return NULL;
        }
        if (stNode->type->kind != FUNCTION) {
            printSemanticError(Operate_Basic_As_Func, root->line);
            return NULL;
        }
        if (!strcmp(node2->typename, "Args")) {
            SymbolTableNode tmpStNode = getSymbolTableNode(node0->name, curDepth);
            if (tmpStNode != NULL) {
                if (tmpStNode->type->kind != FUNCTION) {
                    printSemanticError(Operate_Basic_As_Func, root->line);
                    return NULL;
                }
            } 
            else {
                printSemanticError(Undefined_Function, root->line);
                return NULL;
            }
            if (tmpStNode->type->u.function.parameters == NULL) {
                printSemanticError(Func_Call_Parameter_Dismatch, root->line);
                return NULL;
            }
            else {
                int tmpParaNum = 0;
                TreeNode* curNode = node2;
                while (1) {
                    tmpParaNum++;
                    if (getChild(curNode, 1) == NULL) {
                        break;
                    }
                    curNode = getChild(curNode, 2);
                }
                if (tmpParaNum != tmpStNode->type->u.function.paraNum) {
                    printSemanticError(Func_Call_Parameter_Dismatch, root->line);
                    return NULL;
                }
                if (Args(node2, tmpStNode->type->u.function.parameters) == 0) {
                    return tmpStNode->type->u.function.returnType;
                }
                else {
                    return NULL;
                }
            }
        }
        else if (!strcmp(node2->typename, "RP")) {
            if (stNode->type->u.function.paraNum != 0) {
                printSemanticError(Func_Call_Parameter_Dismatch, root->line);
            }
            return stNode->type->u.function.returnType;
        }
    }
    return NULL;
}

int Args(TreeNode *root, FieldList parameters) {
    /*
        Args -> Exp COMMA Args
        | Exp
    */

    // printf("Args...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);
    TreeNode* node2 = getChild(root, 2);

    if (node0 != NULL) {
        Type type = Exp(node0);
        if (type == NULL) {
            return -1;
        }
        if (parameters == NULL) {
            printSemanticError(Func_Call_Parameter_Dismatch, root->line);
            return -1;
        }
        if (!parameters->type || !typeEq(type, parameters->type)) {
            printSemanticError(Func_Call_Parameter_Dismatch, root->line);
            return -1;
        }
        if ((node1 != NULL) && (node2 != NULL)) {
            return Args(node2, parameters->nextFieldList);
        }
    }
    return 0;
}

FieldList StructDef(TreeNode *root, char *name) {
    /*
        Def -> Specifier DecList SEMI
        DecList -> Dec
        | Dec COMMA DecList
    */

    // printf("StructDef...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);
    TreeNode* tmpNode = node1;
    Type type = Specifier(node0);
    FieldList field = NULL;
    FieldList currentField = NULL;
    while (getChild(tmpNode, 1) != NULL) {
        TreeNode* tmpNode0 = getChild(tmpNode, 0);
        FieldList tmpField = StructDec(tmpNode0, type);
        char* tmpName = (char *)malloc(1 + strlen(name) + strlen(tmpField->name));
        strcpy(tmpName, tmpField->name);
        strcat(tmpName, name);
        if (getStruct(tmpName) != NULL) {
            printSemanticError(Redefined_Field, tmpNode0->line);
            return NULL;
        }
        else {
            insertStruct(tmpName, tmpField->type);
        }
        if (field == NULL) {
            field = tmpField;
            currentField = field;
        }
        else {
            currentField->nextFieldList = tmpField;
            currentField = currentField->nextFieldList;
        }
        tmpNode = getChild(tmpNode, 2);
    }
    TreeNode* tmpNode0 = getChild(tmpNode, 0);
    FieldList tmpField = StructDec(tmpNode0, type);
    char* tmpName = (char *)malloc(1 + strlen(name) + strlen(tmpField->name));
    strcpy(tmpName, tmpField->name);
    strcat(tmpName, name);
    if (getStruct(tmpName) != NULL) {
        printSemanticError(Redefined_Field, tmpNode0->line);
        return NULL;
    }
    else {
        insertStruct(tmpName, tmpField->type);
    }
    if (field == NULL) {
        field = tmpField;
        currentField = field;
    }
    else {
        currentField->nextFieldList = tmpField;
        currentField = currentField->nextFieldList;
    }
    return field;
}

FieldList StructDec(TreeNode *root, Type type) {
    /*
        Dec -> VarDec
        | VarDec ASSIGNOP Exp
    */

    // printf("StructDec...\n");

    TreeNode* node0 = getChild(root, 0);
    TreeNode* node1 = getChild(root, 1);
    
    if (node0 == NULL) {
        return NULL;
    }
    FieldList field = VarDec(node0, type);
    if (node1 != NULL) {
        // VarDec ASSIGNOP Exp
        printSemanticError(Redefined_Field, root->line);
    }
    return field;
}
