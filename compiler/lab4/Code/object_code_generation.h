#include "tree.h"
#include "symboltable.h"
#include "Intermediate_code_generation.h"
#include "semantic.h"

extern Code code; // 中间代码

typedef struct VarOffset_ *VarOffset;
typedef struct Register
{
    bool used;
    char *name;
    VarOffset variable;
} Register;

typedef struct VarOffset_
{
    char *name;
    int reg;
    int offset;
    VarOffset next;
} VarOffset_;

void initVariable(OPRAND opr);
void addr_scanning(Code curCode);

/* 初始化所有寄存器 */
void initRegisters();
/* 寻找合适寄存器并填入操作内容 */
int findRegisters(OPRAND op, FILE *file);
/* 将寄存器值存回原地址 */
void SaveRegister(int index, FILE *file);
/* 获取操作数偏移量 */
VarOffset getVarOffset(OPRAND op);
/* 创建操作数偏移量 */
void createVarOffset(OPRAND op);

/* 目标代码生成 */
void generateObjectCode(char *argv);
void generateLableObjectCode(Code curCode, FILE *file);
void generateFuncObjectCode(Code curCode, FILE *file);
void generateAssignObjectCode(Code curCode, FILE *file);
void generateArithmeticCode(char *opType, Code curCode, FILE *file);
void generateAddObjectCode(Code curCode, FILE *file);
void generateSubObjectCode(Code curCode, FILE *file);
void generateMulObjectCode(Code curCode, FILE *file);
void generateDivObjectCode(Code curCode, FILE *file);
void generateGetAddrObjectCode(Code curCode, FILE *file);
void generateGetContentObjectCode(Code curCode, FILE *file);
void generateToAddrObjectCode(Code curCode, FILE *file);
void generateGotoObjectCode(Code curCode, FILE *file);
void generateIfObjectCode(Code curCode, FILE *file);
void generateReturnObjectCode(Code curCode, FILE *file);
void generateDecObjectCode(Code curCode, FILE *file);
void generateArgObjectCode(Code curCode, FILE *file);
void generateCallObjectCode(Code curCode, FILE *file);
void generateParamObjectCode(Code curCode, FILE *file);
void generateReadObjectCode(Code curCode, FILE *file);
void generateWriteObjectCode(Code curCode, FILE *file);