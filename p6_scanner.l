%option c++ prefix="p6_scanner_" outfile="p6_scanner.cpp"
%option stack noyywrap yylineno 8bit debug
%{ 
// make relevant includes before including the parser's tab file
#include <string>
#include <cdk/ast/sequence_node.h>
#include <cdk/ast/expression_node.h>
#include <cdk/ast/lvalue_node.h>
#include "p6_parser.tab.h"

// don't change this
#define yyerror LexerError
%}
%x X_STRING X_COMMENT
%%
  yydebug=1; set_debug(1);

"--".*                 ; /* ignore comments */
"/*"                   yy_push_state(X_COMMENT);
<X_COMMENT>"/*"        yy_push_state(X_COMMENT);
<X_COMMENT>"*/"        yy_pop_state();
<X_COMMENT>.           ;
<X_COMMENT>\n          ;

">="                   return tGE; 
"<="                   return tLE; 
"=="                   return tEQ; 
"!="                   return tNE;
"->"                   return tARROW;

"while"                return tWHILE; 
"if"                   return tIF; 
"else"                 return tELSE; 
"elif"                 return tELIF;
"!!"                   return tPRINTNL; 
"!"                    return tPRINT; 
"input"                return tINPUT; 
"begin"                return tBEGIN; 
"end"                  return tEND; 
"next"                 return tNEXT;
"sizeof"               return tSIZEOF;
"stop"                 return tSTOP;
"return"               return tRETURN;

"forward"              return tFORWARD;
"extern"               return tEXTERN;

"public"               return tPUBLIC;
"auto"                 return tAUTO;

"void"                 return tTYPEVOID;
"int"                  return tTYPEINT;
"real"                 return tTYPEREAL;
"string"               return tTYPESTRING;
"null"                 return tNULL;



[A-Za-z][A-Za-z0-9_]*  yylval.s = new std::string(yytext); return tIDENTIFIER;

\"                     yy_push_state(X_STRING); yylval.s = new std::string("");
<X_STRING>\"           yy_pop_state(); return tSTRING;
<X_STRING>\\\"         *yylval.s += yytext + 1;
<X_STRING>.            *yylval.s += yytext;
<X_STRING>\n           yyerror("newline in string");

[0-9]+                 yylval.i = strtol(yytext, nullptr, 10); return tINTEGER;

[-()<>=+*/%;{},.\[\]?]       return *yytext;

[ \t\n]+               ; /* ignore whitespace */

.                      yyerror("Unknown character");

%%
