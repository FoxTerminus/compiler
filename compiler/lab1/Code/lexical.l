%{
#include <stdio.h>
#include "syntax.tab.h"
#define maxn 100010
int yycolumn = 1;
int error_line[maxn];
int has_error = 0;
#define YY_USER_ACTION \
    yylloc.first_line = yylloc.last_line = yylineno; \
    yylloc.first_column = yycolumn; \
    yylloc.last_column = yycolumn + yyleng - 1; \
    yycolumn += yyleng;
%}
%option yylineno
DIGIT       [0-9]
LETTER      [a-zA-Z]
_LETTER     [a-zA-Z_]
INT         (0[xX][0-9a-fA-F]+)|(0[0-7]+)|([1-9][0-9]*|0)
FLOAT       {INT}"."{DIGIT}+
ID          {_LETTER}({_LETTER}|{DIGIT})*
SEMI        ;
COMMA       ,
ASSIGNOP    =
RELOP       >|<|>=|<=|==|!=
PLUS        "+"
MINUS       "-"
STAR        "*"
DIV         "/"
AND         "&&"
OR          "||"
DOT         "."
NOT         "!"
TYPE        "int"|"float"
LP          "("
RP          ")"
LB          "["
RB          "]"
LC          "{"
RC          "}"
STRUCT      "struct"
RETURN      return
IF          if
ELSE        else
WHILE       while
next_line   "\n"
whitespace  [ \r\t]
%%
{STRUCT} {
    yylval.INDEX = createNode("STRUCT", yytext, 1, yylineno);
    return STRUCT;
}
{RETURN} {
    yylval.INDEX = createNode("RETURN", yytext, 1, yylineno);
    return RETURN;
}
{IF} {
    yylval.INDEX = createNode("IF", yytext, 1, yylineno);
    return IF;
}
{ELSE} {
    yylval.INDEX = createNode("ELSE", yytext, 1, yylineno);
    return ELSE;
}
{WHILE} {
    yylval.INDEX = createNode("WHILE", yytext, 1, yylineno);
    return WHILE;
}
{TYPE} {
    yylval.INDEX = createNode("TYPE", yytext, 1, yylineno);
    return TYPE;
}
{INT} {
    yylval.INDEX = createNode("INT", yytext, 1, yylineno);
    return INT;
}
{FLOAT} {
    yylval.INDEX = createNode("FLOAT", yytext, 1, yylineno);
    return FLOAT;
}
{ID} {
    yylval.INDEX = createNode("ID", yytext, 1, yylineno);
    return ID;
}
{SEMI} {
    yylval.INDEX = createNode("SEMI", yytext, 1, yylineno);
    return SEMI;
}
{COMMA} {
    yylval.INDEX = createNode("COMMA", yytext, 1, yylineno);
    return COMMA;
}
{ASSIGNOP} {
    yylval.INDEX = createNode("ASSIGNOP", yytext, 1, yylineno);
    return ASSIGNOP;
}
{RELOP} {
    yylval.INDEX = createNode("RELOP", yytext, 1, yylineno);
    return RELOP;
}
{PLUS} {
    yylval.INDEX = createNode("PLUS", yytext, 1, yylineno);
    return PLUS;
}
{MINUS} {
    yylval.INDEX = createNode("MINUS", yytext, 1, yylineno);
    return MINUS;
}
{STAR} {
    yylval.INDEX = createNode("STAR", yytext, 1, yylineno);
    return STAR;
}
{DIV} {
    yylval.INDEX = createNode("DIV", yytext, 1, yylineno);
    return DIV;
}
{AND} {
    yylval.INDEX = createNode("AND", yytext, 1, yylineno);
    return AND;
}
{OR} {
    yylval.INDEX = createNode("OR", yytext, 1, yylineno);
    return OR;
}
{DOT} {
    yylval.INDEX = createNode("DOT", yytext, 1, yylineno);
    return DOT;
}
{NOT} {
    yylval.INDEX = createNode("NOT", yytext, 1, yylineno);
    return NOT;
}
{LP} {
    yylval.INDEX = createNode("LP", yytext, 1, yylineno);
    return LP;
}
{RP} {
    yylval.INDEX = createNode("RP", yytext, 1, yylineno);
    return RP;
}
{LB} {
    yylval.INDEX = createNode("LB", yytext, 1, yylineno);
    return LB;
}
{RB} {
    yylval.INDEX = createNode("RB", yytext, 1, yylineno);
    return RB;
}
{LC} {
    yylval.INDEX = createNode("LC", yytext, 1, yylineno);
    return LC;
}
{RC} {
    yylval.INDEX = createNode("RC", yytext, 1, yylineno);
    return RC;
}

{next_line}   {yycolumn = 1;} 
{whitespace}  {} 

. {printf("Error type A at Line %d:%s\n", yylineno, yytext);has_error = 1;}

%%
