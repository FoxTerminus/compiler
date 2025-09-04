#include "object_code_generation.h"
#include "Intermediate_code_generation.h"
#include <assert.h>

#define PRECODE ".data\n_prompt: .asciiz \"Enter an integer:\"\n_ret: .asciiz \"\\n\"\n.globl main\n.text\n" \
                "read:\n\tli $v0, 4\n\tla $a0, _prompt\n\tsyscall\n\tli $v0, 5\n\tsyscall\n\tjr $ra\n\n"     \
                "write:\n\tli $v0, 1\n\tsyscall\n\tli $v0, 4\n\tla $a0, _ret\n\tsyscall\n\tmove $v0, $0\n\tjr $ra\n\n"

Register Registers[32];
char *RegName[32] = {"$zero", "$at", 
                     "$v0", "$v1", 
                     "$a0", "$a1", "$a2", "$a3", 
                     "$t0", "$t1", "$t2", "$t3", "$t4", "$t5", "$t6", "$t7", 
                     "$s0", "$s1", "$s2", "$s3", "$s4", "$s5", "$s6", "$s7", 
                     "$t8", "$t9", 
                     "$k0", "$k1", 
                     "$gp", "$sp", "$fp", "$ra"};

int localOffset = 0;
VarOffset varOffsetHead = NULL;

void initVariable(OPRAND opr) 
{
    // if (opr != NULL && opr->kind == IMM_OPRAND) {
    //     opr->is_addr = false;
    // }
    // else if (opr != NULL && opr->kind == ADDR_OPRAND) {
    //     opr->is_addr = true;
    // }
    if (opr == NULL) return;

    if (opr->kind == ADDR_OPRAND) {
        opr->is_addr = true;
        return;
    }

    opr->is_addr = false;
    
    return;
}

void addr_scanning(Code curCode) 
{
    if (curCode == NULL) return;

    switch (curCode->kind)
    {
        case BLANK_OPCODE:
            break;
        case LABEL_OPCODE:
        case FUNC_OPCODE:
        case GOTO_OPCODE:
        case ARG_OPCODE:
        case PARAM_OPCODE:
            initVariable(curCode->opr[0]);
            // curCode->opr[0]->is_addr = false;
            break;
        case ASSIGN_OPCODE:
            initVariable(curCode->opr[0]);
            initVariable(curCode->opr[1]);
            // curCode->opr[0]->is_addr = curCode->opr[1]->is_addr;
            break;
        case PLUS_OPCODE:
        case SUB_OPCODE:
        case MUL_OPCODE:
        case DIV_OPCODE:
            initVariable(curCode->opr[0]);
            initVariable(curCode->opr[1]);
            initVariable(curCode->opr[2]);
            // curCode->opr[0]->is_addr = curCode->opr[1]->is_addr || curCode->opr[2]->is_addr;
            break;
        case RIGHT_ADDR_OPCODE:
        case LEFT_STAR_OPCODE:
            initVariable(curCode->opr[0]);
            initVariable(curCode->opr[1]);
            // curCode->opr[0]->is_addr = true;
            break;
        case RIGHT_STAR_OPCODE:
            initVariable(curCode->opr[0]);
            initVariable(curCode->opr[1]);
            // curCode->opr[1]->is_addr = true;
            break;
        case IF_OPCODE:
            initVariable(curCode->opr[0]);
            initVariable(curCode->opr[1]);
            initVariable(curCode->opr[2]);
            initVariable(curCode->opr[3]);
            // curCode->opr[1]->is_addr = false;
            // curCode->opr[3]->is_addr = false;
            break;
        case RETURN_OPCODE:
        case READ_OPCODE:
        case WRITE_OPCODE:
            initVariable(curCode->opr[0]);
            break;
        case DEC_OPCODE:
        case CALL_OPCODE:
            initVariable(curCode->opr[0]);
            initVariable(curCode->opr[1]);
            // curCode->opr[0]->is_addr = false;
            // curCode->opr[1]->is_addr = false;
            break;
    }

    addr_scanning(curCode->right);
}

void initRegisters()
{
    for (int i = 0; i < 32; i++)
    {
        Registers[i].used = 0;
        Registers[i].name = RegName[i];
        Registers[i].variable = NULL;
    }
}

int findRegisters(OPRAND opr, FILE *file)
{
    if (opr->kind == IMM_OPRAND)
    {
        for (int i = 8; i <= 15; i++)
        {
            if (Registers[i].used == 0)
            {
                Registers[i].used = 1;
                Registers[i].variable = NULL;
                fprintf(file, "\tli %s, %s\n", Registers[i].name, opr->name);
                return i;
            }
        }
    }

    for (int i = 8; i <= 15; i++)
    {
        if (Registers[i].used == 0)
        {
            Registers[i].used = 1;
            // printf("Using register %s for variable t%d\n", Registers[i].name, opr->cnt);
            VarOffset varOffset = getVarOffset(opr);
            assert(varOffset != NULL);
            varOffset->reg = i;
            Registers[i].variable = varOffset;
            if (opr->is_addr)
            {
                fprintf(file, "\taddi %s, $fp, %d\n", Registers[i].name, varOffset->offset);
            }
            else
            {
                fprintf(file, "\tlw %s, %d($fp)\n", Registers[i].name, varOffset->offset);
            }
            return i;
        }
    }

    assert(0 && "No free registers available");
    return 0;
}

VarOffset getVarOffset(OPRAND opr)
{
    // printf("Searching for variable %s %d\n", opr->name, opr->kind);
    VarOffset curvarOffset = varOffsetHead;
    VarOffset ans = NULL;
    while (curvarOffset != NULL)
    {
        if (opr->kind == VARIABLE_OPRAND || opr->kind == ADDR_OPRAND)
        {
            if (curvarOffset->name != NULL && strcmp(curvarOffset->name, opr->name) == 0)
            {
                ans = curvarOffset;
                return ans;
            }
        }
        else if (opr->kind == TEMP_OPRAND)
        {
            // printf("Searching for temp variable t%d\n", opr->cnt);
            char num[32];
            sprintf(num, "%d", opr->cnt);
            // printf("Temp variable name: %s\n", num);
            char name[32] = {'t'};
            strcat(name, num);
            // printf("Full temp variable name: %s\n", name);
            // printf("Current variable name: %s\n", curvarOffset->name);
            if (curvarOffset->name != NULL && strcmp(curvarOffset->name, name) == 0)
            {
                ans = curvarOffset;
                return ans;
            }
        }

        curvarOffset = curvarOffset->next;
    }
    return ans;
}

void SaveRegister(int index, FILE *file)
{
    assert(Registers[index].variable != NULL);
    int offset = Registers[index].variable->offset;
    fprintf(file, "\tsw %s, %d($fp)\n", Registers[index].name, offset);
    for (int i = 8; i <= 15; i++)
    {
        if (Registers[i].used == 1)
        {
            Registers[i].used = 0;
        }
    }
}

void createVarOffset(OPRAND opr)
{
    if (opr->kind == IMM_OPRAND)
    {
        return;
    }

    VarOffset tempvarOffset = getVarOffset(opr);

    if (tempvarOffset == NULL)
    {
        localOffset += 4;
        VarOffset newvarOffset = (VarOffset)malloc(sizeof(VarOffset_));
        if (opr->kind == VARIABLE_OPRAND)
        {
            newvarOffset->name = (char *)malloc(strlen(opr->name) + 1);
            strcpy(newvarOffset->name, opr->name);
        }
        else if (opr->kind == TEMP_OPRAND)
        {
            char num[32];
            sprintf(num, "%d", opr->cnt);
            char name[32] = {'t'};
            strcat(name, num);
            newvarOffset->name = (char *)malloc(strlen(name) + 1);
            strcpy(newvarOffset->name, name);
        }
        newvarOffset->offset = -localOffset;
        newvarOffset->next = varOffsetHead;
        varOffsetHead = newvarOffset;
    }

    // printf("Creating variable offset for %s t%d\n", opr->name, opr->cnt);
}

void generateObjectCode(char *argv)
{
    FILE *file = fopen(argv, "w");
    if (!file) {
        fprintf(stderr, "Error: Cannot open output file %s\n", argv);
        return;
    }
    int count = 0;
    addr_scanning(code);
    fprintf(file, PRECODE);
    initRegisters();
    // printf("Generating object code...\n");
    for (Code curCode = code; curCode != NULL; curCode = curCode->right)
    {
        count++;
        // printf("Generating code for line %d\n", count);
        switch (curCode->kind)
        {
        case LABEL_OPCODE:
            generateLableObjectCode(curCode, file);
            break;
        case FUNC_OPCODE:
            generateFuncObjectCode(curCode, file);
            break;
        case ASSIGN_OPCODE:
            generateAssignObjectCode(curCode, file);
            break;
        case PLUS_OPCODE:
            generateAddObjectCode(curCode, file);
            break;
        case SUB_OPCODE:
            generateSubObjectCode(curCode, file);
            break;
        case MUL_OPCODE:
            generateMulObjectCode(curCode, file);
            break;
        case DIV_OPCODE:
            generateDivObjectCode(curCode, file);
            break;
        case RIGHT_ADDR_OPCODE:
            generateGetAddrObjectCode(curCode, file);
            break;
        case RIGHT_STAR_OPCODE:
            generateGetContentObjectCode(curCode, file);
            break;
        case LEFT_STAR_OPCODE:
            generateToAddrObjectCode(curCode, file);
            break;
        case GOTO_OPCODE:
            generateGotoObjectCode(curCode, file);
            break;
        case IF_OPCODE:
            generateIfObjectCode(curCode, file);
            break;
        case RETURN_OPCODE:
            generateReturnObjectCode(curCode, file);
            break;
        case DEC_OPCODE:
            generateDecObjectCode(curCode, file);
            break;
        case ARG_OPCODE:
            generateArgObjectCode(curCode, file);
            break;
        case CALL_OPCODE:
            generateCallObjectCode(curCode, file);
            break;
        case PARAM_OPCODE:
            generateParamObjectCode(curCode, file);
            break;
        case READ_OPCODE:
            generateReadObjectCode(curCode, file);
            break;
        case WRITE_OPCODE:
            generateWriteObjectCode(curCode, file);
            break;
        default:
            fprintf(stderr, "Unknown code kind: %d\n", curCode->kind);
        }
    }
    fclose(file);
}

void generateLableObjectCode(Code curCode, FILE *file) 
{
    fprintf(file, "%s:\n", curCode->opr[0]->name);
}

void generateFuncObjectCode(Code curCode, FILE *file)
{
    fprintf(file, "%s:\n", curCode->opr[0]->name);
    fprintf(file, "\taddi $sp, $sp, -8\n");
    fprintf(file, "\tsw $fp, 0($sp)\n");
    fprintf(file, "\tsw $ra, 4($sp)\n");
    fprintf(file, "\tmove $fp, $sp\n");
    localOffset = 0;
    int paramCount = 0;

    Code paramCode = curCode->right;
    while (paramCode != NULL && paramCode->kind == PARAM_OPCODE)
    {
        VarOffset param = (VarOffset)malloc(sizeof(VarOffset_));
        param->name = (char *)malloc(strlen(paramCode->opr[0]->name) + 1);
        strcpy(param->name, paramCode->opr[0]->name);
        param->offset = 8 + paramCount * 4;
        param->next = varOffsetHead;
        varOffsetHead = param;
        paramCount++;
        paramCode = paramCode->right;
    }

    // printf("paramCount = %d\n", paramCount);

    while (paramCode != NULL && paramCode->kind != FUNC_OPCODE)
    {
        switch (paramCode->kind)
        {
            case ASSIGN_OPCODE:
                // printf("ASSIGN_OPCODE\n");
                createVarOffset(paramCode->opr[0]);
                createVarOffset(paramCode->opr[1]);
                // printf("Variable %s created with offset %d\n", paramCode->opr[0]->name, localOffset);
                break;
            case PLUS_OPCODE:
            case SUB_OPCODE:
            case MUL_OPCODE:
            case DIV_OPCODE:
                createVarOffset(paramCode->opr[2]);
                createVarOffset(paramCode->opr[0]);
                createVarOffset(paramCode->opr[1]);
                break;
            case DEC_OPCODE:
                // printf("DEC_OPCODE\n");
                localOffset += atoi(paramCode->opr[1]->name);
                VarOffset array = (VarOffset)malloc(sizeof(VarOffset_));
                array->name = (char *)malloc(strlen(paramCode->opr[0]->name) + 1);
                strcpy(array->name, paramCode->opr[0]->name);
                array->offset = (-1) * localOffset;
                array->next = varOffsetHead;
                varOffsetHead = array;
                // printf("Array %s created with offset %d\n", array->name, array->offset);
                break;
            case IF_OPCODE:
                // printf("IF_OPCODE\n");
                createVarOffset(paramCode->opr[0]);
                createVarOffset(paramCode->opr[2]);
                // printf("Variable %s created with offset %d\n", paramCode->opr[0]->name, localOffset);
                break;
            case CALL_OPCODE:
                createVarOffset(paramCode->opr[0]);
                break;
            case ARG_OPCODE:
            case READ_OPCODE:
            case WRITE_OPCODE:
                createVarOffset(paramCode->opr[0]);
                break;
            default:
                break;
        }
        paramCode = paramCode->right;
    }

    fprintf(file, "\taddi $sp, $sp, %d\n", (-1) * localOffset);
    
    for (int i = 8; i <= 15; i++)
    {
        // if (Registers[i].used == 1)
        // {
        //     Registers[i].used = 0;
        // }
        Registers[i].used = 0;
        Registers[i].variable = NULL;
    }

    // printf("Function %s generated with local offset %d\n", curCode->opr[0]->name, localOffset);
}

void generateAssignObjectCode(Code curCode, FILE *file)
{
    OPRAND leftOp = curCode->opr[0];
    OPRAND rightOp = curCode->opr[1];
    // printf("left_addr: %d, right_addr: %d\n", leftOp->is_addr, rightOp->is_addr);
    int rightIndex = findRegisters(rightOp, file);
    // printf("Right operand %s found in register %s\n", rightOp->name, Registers[rightIndex].name);
    int leftIndex = findRegisters(leftOp, file);
        // printf("Assigning to address of temporary variable %s\n", leftOp->name);
        // VarOffset rightVarOffset = getVarOffset(rightOp);
        // VarOffset leftVarOffset = getVarOffset(leftOp);
        // assert(leftVarOffset != NULL);
        // assert(rightVarOffset != NULL);
        // for (int i = 8; i <= 15; i++) 
        // {
        //     if (Registers[i].used == 0)
        //     {
        //         leftIndex = i;
        //     }
        // }
        // Registers[leftIndex].used = 1;
        // Registers[leftIndex].variable = leftVarOffset;
    fprintf(file, "\tmove %s, %s\n", Registers[leftIndex].name, Registers[rightIndex].name);
    SaveRegister(leftIndex, file);
    Registers[leftIndex].used = 0;
}

void generateAddObjectCode(Code curCode, FILE *file)
{
    int resultIndex = findRegisters(curCode->opr[0], file);
    int op1Index = findRegisters(curCode->opr[1], file);
    int op2Index = findRegisters(curCode->opr[2], file);
    fprintf(file, "\tadd %s, %s, %s\n", Registers[resultIndex].name, Registers[op1Index].name, Registers[op2Index].name);
    SaveRegister(resultIndex, file);
}

void generateSubObjectCode(Code curCode, FILE *file)
{
    int resultIndex = findRegisters(curCode->opr[0], file);
    int op1Index = findRegisters(curCode->opr[1], file);
    int op2Index = findRegisters(curCode->opr[2], file);
    fprintf(file, "\tsub %s, %s, %s\n", Registers[resultIndex].name, Registers[op1Index].name, Registers[op2Index].name);
    SaveRegister(resultIndex, file);
}

void generateMulObjectCode(Code curCode, FILE *file)
{
    int resultIndex = findRegisters(curCode->opr[0], file);
    int op1Index = findRegisters(curCode->opr[1], file);
    int op2Index = findRegisters(curCode->opr[2], file);
    fprintf(file, "\tmul %s, %s, %s\n", Registers[resultIndex].name, Registers[op1Index].name, Registers[op2Index].name);
    SaveRegister(resultIndex, file);
}

void generateDivObjectCode(Code curCode, FILE *file)
{
    int op1Index = findRegisters(curCode->opr[1], file);
    int op2Index = findRegisters(curCode->opr[2], file);
    int resultIndex = findRegisters(curCode->opr[0], file);
    // fprintf(file, "\tdiv %s, %s, %s\n", Registers[resultIndex].name, Registers[op1Index].name, Registers[op2Index].name);
    fprintf(file, "\tdiv %s, %s\n", Registers[op1Index].name, Registers[op2Index].name);
    fprintf(file, "\tmflo %s\n", Registers[resultIndex].name);
    SaveRegister(resultIndex, file);
}

void generateGetAddrObjectCode(Code curCode, FILE *file)
{
    // printf("Generating address for %s\n", curCode->opr[0]->name);
    // int resultIndex = findRegisters(curCode->opr[0], file);
    // int opIndex = findRegisters(curCode->opr[1], file);
    // fprintf(file, "\taddi %s, $fp, %d\n", Registers[resultIndex].name, Registers[opIndex].variable->offset);
    // SaveRegister(resultIndex, file);
    // printf("Address for %s generated in %s\n", curCode->opr[0]->name, Registers[resultIndex].name);
}

void generateGetContentObjectCode(Code curCode, FILE *file)
{
    // printf("Generating content for %s\n", curCode->opr[0]->name);
    int opIndex = findRegisters(curCode->opr[1], file);
    int resultIndex = findRegisters(curCode->opr[0], file);
    fprintf(file, "\tlw %s, 0(%s)\n", Registers[resultIndex].name, Registers[opIndex].name);
    SaveRegister(resultIndex, file);
}

void generateToAddrObjectCode(Code curCode, FILE *file)
{
    // printf("Generating address for %s\n", curCode->opr[1]->name);
    int opIndex = findRegisters(curCode->opr[0], file);
    int resultIndex = findRegisters(curCode->opr[1], file);
    fprintf(file, "\tsw %s, 0(%s)\n", Registers[resultIndex].name, Registers[opIndex].name);
    SaveRegister(resultIndex, file);
}

void generateGotoObjectCode(Code curCode, FILE *file)
{
    fprintf(file, "\tj %s\n", curCode->opr[0]->name);
}

void generateIfObjectCode(Code curCode, FILE *file)
{
    int op1Index = findRegisters(curCode->opr[0], file);
    int op2Index = findRegisters(curCode->opr[2], file);
    if (strcmp(curCode->opr[1]->name, "==") == 0)
    {
        fprintf(file, "\tbeq %s, %s, %s\n", Registers[op1Index].name, Registers[op2Index].name, curCode->opr[3]->name);
    }
    else if (strcmp(curCode->opr[1]->name, "!=") == 0)
    {
        fprintf(file, "\tbne %s, %s, %s\n", Registers[op1Index].name, Registers[op2Index].name, curCode->opr[3]->name);
    }
    else if (strcmp(curCode->opr[1]->name, ">") == 0)
    {
        fprintf(file, "\tbgt %s, %s, %s\n", Registers[op1Index].name, Registers[op2Index].name, curCode->opr[3]->name);
    }
    else if (strcmp(curCode->opr[1]->name, "<") == 0)
    {
        fprintf(file, "\tblt %s, %s, %s\n", Registers[op1Index].name, Registers[op2Index].name, curCode->opr[3]->name);
    }
    else if (strcmp(curCode->opr[1]->name, ">=") == 0)
    {
        fprintf(file, "\tbge %s, %s, %s\n", Registers[op1Index].name, Registers[op2Index].name, curCode->opr[3]->name);
    }
    else if (strcmp(curCode->opr[1]->name, "<=") == 0)
    {
        fprintf(file, "\tble %s, %s, %s\n", Registers[op1Index].name, Registers[op2Index].name, curCode->opr[3]->name);
    }
    Registers[op1Index].used = 0;
    Registers[op2Index].used = 0;
}

void generateReturnObjectCode(Code curCode, FILE *file)
{
    fprintf(file, "\tlw $ra, 4($fp)\n");
    fprintf(file, "\taddi $sp, $fp, 8\n");
    int index = findRegisters(curCode->opr[0], file);
    fprintf(file, "\tlw $fp, 0($fp)\n");
    fprintf(file, "\tmove $v0, %s\n", Registers[index].name);
    fprintf(file, "\tjr $ra\n");
    for (int i = 8; i <= 15; i++)
    {
        if (Registers[i].used == 1)
        {
            Registers[i].used = 0;
        }
    }
}

void generateDecObjectCode(Code curCode, FILE *file)
{
    return;
}

// void generateArgObjectCode(Code curCode, FILE *file)
// {
//     int argCount = 0;
//     if (curCode->kind == ARG_OPCODE)
//     {
//         while (curCode->kind == ARG_OPCODE)
//         {
//             argCount++;
//             fprintf(file, "\taddi $sp, $sp, -4\n");
//             int free = findRegisters(curCode->opr[0], file);
//             fprintf(file, "\tsw %s, 0($sp)\n", Registers[free].name);
//             curCode = curCode->right;
//             Registers[free].used = 0;
//         }
//     }
//     OPRAND left = curCode->opr[0];
//     OPRAND right = curCode->opr[1];
//     fprintf(file, "\tjal %s\n", right->name);
//     fprintf(file, "\taddi $sp, $sp, %d\n", argCount * 4);
//     int leftIndex = findRegisters(left, file);
//     fprintf(file, "\tmove %s, $v0\n", Registers[leftIndex].name);
//     SaveRegister(leftIndex, file);
// }

// void generateCallObjectCode(Code curCode, FILE *file)
// {
//     return;
// }

void generateArgObjectCode(Code curCode, FILE *file) 
{
    // 由generateCallObjectCode统一处理
    return;
}

void generateCallObjectCode(Code curCode, FILE *file) 
{
    int argCount = 0;
    Code p = curCode->left;
    // 统计CALL指令前的连续ARG指令
    while (p != NULL && p->kind == ARG_OPCODE) {
        argCount++;
        p = p->left;
    }

    if (argCount > 0) {
        OPRAND* args = (OPRAND*)malloc(argCount * sizeof(OPRAND));
        int index = 0;
        p = curCode->left;
        // 收集参数（从最后一个到第一个）
        while (p != NULL && p->kind == ARG_OPCODE) {
            args[index++] = p->opr[0];
            p = p->left;
        }

        // 按从右向左顺序压栈
        for (int i = argCount - 1; i >= 0; i--) {
            int reg_index = findRegisters(args[i], file);
            fprintf(file, "\taddi $sp, $sp, -4\n");
            fprintf(file, "\tsw %s, 0($sp)\n", Registers[reg_index].name);
            Registers[reg_index].used = 0;
        }
        free(args);
    }

    // 函数调用
    fprintf(file, "\tjal %s\n", curCode->opr[1]->name);

    // 清理栈空间
    if (argCount > 0) {
        fprintf(file, "\taddi $sp, $sp, %d\n", argCount * 4);
    }

    // 处理返回值
    if (curCode->opr[0] != NULL) {
        int reg_index = findRegisters(curCode->opr[0], file);
        fprintf(file, "\tmove %s, $v0\n", Registers[reg_index].name);
        SaveRegister(reg_index, file);
    }
}

void generateParamObjectCode(Code curCode, FILE *file)
{
    return;
}

void generateReadObjectCode(Code curCode, FILE *file)
{
    fprintf(file, "\taddi $sp, $sp, -4\n");
    fprintf(file, "\tsw $ra, 0($sp)\n");
    fprintf(file, "\tjal read\n");
    fprintf(file, "\tlw $ra, 0($sp)\n");
    fprintf(file, "\taddi $sp, $sp, 4\n");
    int index = findRegisters(curCode->opr[0], file);
    fprintf(file, "\tmove %s, $v0\n", Registers[index].name);
    SaveRegister(index, file);
}

void generateWriteObjectCode(Code curCode, FILE *file)
{
    int index = findRegisters(curCode->opr[0], file);
    fprintf(file, "\tmove $a0, %s\n", Registers[index].name);
    fprintf(file, "\taddi $sp, $sp, -4\n");
    fprintf(file, "\tsw $ra, 0($sp)\n");
    fprintf(file, "\tjal write\n");
    fprintf(file, "\tlw $ra, 0($sp)\n");
    fprintf(file, "\taddi $sp, $sp, 4\n");
    for (int i = 8; i <= 15; i++)
    {
        if (Registers[i].used == 1)
        {
            Registers[i].used = 0;
        }
    }
}