%{
#include "tree.h"
#include "lex.yy.c"
#define maxn 100010
extern int yylex();
extern int error_line[maxn];
extern TreeNode* root;
extern int has_error;
%}

%union {
    TreeNode* INDEX;
}

%token<INDEX> DIGIT LETTER _LETTER INT FLOAT ID SEMI COMMA ASSIGNOP RELOP PLUS MINUS STAR DIV AND OR DOT NOT TYPE LP RP LB RB LC RC STRUCT RETURN IF ELSE WHILE next_line whitespace

%type<INDEX> Program ExtDefList ExtDef ExtDecList Specifier StructSpecifier OptTag Tag VarDec FunDec VarList ParamDec CompSt StmtList Stmt DefList Def DecList Dec Exp Args

%right ASSIGNOP 
%left OR AND 
%left RELOP 
%left PLUS MINUS 
%left STAR DIV 
%right NOT 
%left LP RP LB RB DOT
%nonassoc LOWER_THAN_ELSE 
%nonassoc ELSE

%%

Program : ExtDefList { $$ = createNode("Program", "", 0, @$.first_line); if ($1) addChild($$, $1); root = $$; }
    ;

ExtDefList : ExtDef ExtDefList { $$ = createNode("ExtDefList", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); }
    | { $$ = NULL; }
    ;

ExtDef : Specifier ExtDecList SEMI { $$ = createNode("ExtDef", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Specifier SEMI { $$ = createNode("ExtDef", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); }
    | Specifier FunDec CompSt { $$ = createNode("ExtDef", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | error SEMI { $$ = NULL; has_error = 1; }
    ;

ExtDecList : VarDec { $$ = createNode("ExtDecList", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | VarDec COMMA ExtDecList { $$ = createNode("ExtDecList", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    ;

Specifier : TYPE { $$ = createNode("Specifier", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | StructSpecifier { $$ = createNode("Specifier", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    ;

StructSpecifier : STRUCT OptTag LC DefList RC { $$ = createNode("StructSpecifier", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); if ($4) addChild($$, $4); if ($5) addChild($$, $5); }
    | STRUCT Tag { $$ = createNode("StructSpecifier", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); }
    | STRUCT OptTag LC error RC { $$ = NULL; has_error = 1; }
    ;

OptTag : ID { $$ = createNode("OptTag", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | /* empty */ { $$ = NULL; }
    ;

Tag : ID { $$ = createNode("Tag", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    ;

VarDec : ID { $$ = createNode("VarDec", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | VarDec LB INT RB { $$ = createNode("VarDec", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); if ($4) addChild($$, $4); }
    | VarDec LB error RB { $$ = NULL; has_error = 1; }
    ;

FunDec : ID LP VarList RP { $$ = createNode("FunDec", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); if ($4) addChild($$, $4); }
    | ID LP RP { $$ = createNode("FunDec", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    ;

VarList : ParamDec COMMA VarList { $$ = createNode("VarList", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | ParamDec { $$ = createNode("VarList", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | error COMMA VarList { $$ = NULL; has_error = 1; }
    ;

ParamDec : Specifier VarDec { $$ = createNode("ParamDec", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); }
    ;

CompSt : LC DefList StmtList RC { $$ = createNode("CompSt", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); if ($4) addChild($$, $4); }
    | error RC { $$ = NULL; has_error = 1; }
    ;

StmtList : Stmt StmtList { $$ = createNode("StmtList", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); }
    | /* empty */ { $$ = NULL; }
    ;

Stmt : Exp SEMI { $$ = createNode("Stmt", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); }
    | CompSt { $$ = createNode("Stmt", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | RETURN Exp SEMI { $$ = createNode("Stmt", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | IF LP Exp RP Stmt %prec LOWER_THAN_ELSE { $$ = createNode("Stmt", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); if ($4) addChild($$, $4); if ($5) addChild($$, $5); }
    | IF LP Exp RP Stmt ELSE Stmt { $$ = createNode("Stmt", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); if ($4) addChild($$, $4); if ($5) addChild($$, $5); if ($6) addChild($$, $6); if ($7) addChild($$, $7); }
    | WHILE LP Exp RP Stmt { $$ = createNode("Stmt", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); if ($4) addChild($$, $4); if ($5) addChild($$, $5); }
    | error SEMI { $$ = NULL; has_error = 1;}
    ;

DefList : Def DefList { $$ = createNode("DefList", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); }
    | /* empty */ { $$ = NULL; }
    ;

Def : Specifier DecList SEMI { $$ = createNode("Def", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Specifier error SEMI { $$ = NULL; has_error = 1; }
    ;

DecList : Dec { $$ = createNode("DecList", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | Dec COMMA DecList { $$ = createNode("DecList", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    ;

Dec : VarDec { $$ = createNode("Dec", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | VarDec ASSIGNOP Exp { $$ = createNode("Dec", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    ;

Exp : Exp ASSIGNOP Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Exp AND Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Exp OR Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Exp RELOP Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Exp PLUS Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Exp MINUS Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Exp STAR Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Exp DIV Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | LP Exp RP { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | MINUS Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); }
    | NOT Exp { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); }
    | ID LP Args RP { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); if ($4) addChild($$, $4); }
    | ID LP RP { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Exp LB Exp RB { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); if ($4) addChild($$, $4); }
    | Exp DOT ID { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | ID { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | INT { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | FLOAT { $$ = createNode("Exp", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    | Exp ASSIGNOP error { $$ = NULL; has_error = 1; }
    | Exp AND error { $$ = NULL; has_error = 1; }
    | Exp OR error { $$ = NULL; has_error = 1; }
    | Exp RELOP error { $$ = NULL; has_error = 1; }
    | Exp PLUS error { $$ = NULL; has_error = 1; }
    | Exp MINUS error { $$ = NULL; has_error = 1; }
    | Exp STAR error { $$ = NULL; has_error = 1; }
    | Exp DIV error { $$ = NULL; has_error = 1; }
    | LP error RP { $$ = NULL; has_error = 1; }
    | MINUS error { $$ = NULL; has_error = 1; }
    | NOT error { $$ = NULL; has_error = 1; }
    ;

Args : Exp COMMA Args { $$ = createNode("Args", "", 0, @$.first_line); if ($1) addChild($$, $1); if ($2) addChild($$, $2); if ($3) addChild($$, $3); }
    | Exp { $$ = createNode("Args", "", 0, @$.first_line); if ($1) addChild($$, $1); }
    ;
%%

int yyerror(char *s){
    printf("Error type B at Line %d:%s.\n", yylineno, s);
    has_error = 1;
}

int main(int argc, char** argv) {
    // 检查命令行参数数量，如果小于等于 1 个参数，说明没有提供文件名，程序退出
    if (argc <= 1) {
        return 1;
    }

    // 尝试以只读模式打开命令行参数指定的文件
    FILE* f = fopen(argv[1], "r");
    if (!f) {
        // 如果文件打开失败，使用 perror 输出错误信息
        perror(argv[1]);
        return 1;
    }

    // 调用 yyrestart 函数，将输入流设置为打开的文件
    yyrestart(f);

    // 调用 yyparse 函数进行解析
    yyparse();
    if(!has_error)traverse(root,0);
    // 关闭文件
    fclose(f);

    return 0;
}
