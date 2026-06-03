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
%x X_STRING X_COMMENT X_STRING_BACKSLASH X_INVALID_STRING

DIGIT       [0-9]
EXPONENT    [eE][-+]?{DIGIT}+
REAL        {DIGIT}+{EXPONENT}|({DIGIT}+"."{DIGIT}*|{DIGIT}*"."{DIGIT}+){EXPONENT}?
INT         [1-9]{DIGIT}*|0
BASE9       0[0-8]*
BALBASE3    0t[-+0]+

%%
  yydebug=1; set_debug(1);

"/*"                   yy_push_state(X_COMMENT);
<X_COMMENT>"/*"        yy_push_state(X_COMMENT);
<X_COMMENT>"*/"        yy_pop_state();
<X_COMMENT>.           ;
<X_COMMENT>\n          ;
"//".*$                { ; /* ignore comments */}

">="                   return tGE; 
"<="                   return tLE; 
"=="                   return tEQ; 
"!="                   return tNE;
"->"                   return tARROW;
"&&"                   return tAND;
"||"                   return tOR;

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
<X_STRING>\\           yy_push_state(X_STRING_BACKSLASH);
<X_STRING>\"           yy_pop_state(); return tSTRING;
<X_STRING>.            *yylval.s += yytext;

<X_INVALID_STRING>\"                 yy_pop_state(); return tSTRING;
<X_INVALID_STRING>.                  ;
<X_INVALID_STRING>\n                 { yyerror("Unterminated string literal"); yy_pop_state(); }

<X_STRING_BACKSLASH>n           { *yylval.s += '\n'; yy_pop_state(); }
<X_STRING_BACKSLASH>r           { *yylval.s += '\r'; yy_pop_state(); }
<X_STRING_BACKSLASH>t           { *yylval.s += '\t'; yy_pop_state(); }
<X_STRING_BACKSLASH>\"          { *yylval.s += '"'; yy_pop_state();  }
<X_STRING_BACKSLASH>0           { yy_pop_state(); yy_pop_state(); yy_push_state(X_INVALID_STRING); }
<X_STRING_BACKSLASH>\\          { *yylval.s += '\\'; yy_pop_state(); }

<X_STRING_BACKSLASH>[0-7]{1,3}  {
                            *yylval.s += (char)(unsigned char)strtoul(yytext, nullptr, 8);
                            yy_pop_state();
                          }

<X_STRING_BACKSLASH>.         *yylval.s += yytext[0]; yy_pop_state();

{INT}                     { yylval.i = strtoll(yytext, nullptr, 10); return tINTEGER;}
{REAL}                    { yylval.s = new std::string(yytext);     return tREAL;}
{BASE9}                   { yylval.i = strtol(yytext, nullptr, 9);  return tINTEGER;}
{BALBASE3}                {
                            yylval.ll = 0;
                            const char* p = yytext + 2;
                            do {
                                int digit;
                                switch (*p) {
                                    case '+': digit = 1; break;
                                    case '0': digit = 0; break;
                                    case '-': digit = -1; break;
                                    default: throw std::string("invalid ternary digit");
                                }
                                yylval.ll = yylval.ll * 3 + digit;
                                ++p;
                            } while (*p);
                            return tINTEGER;
                          }

[-()<>=+*/%~;{},.\[\]?]       return *yytext;

[ \t\n]+               ; /* ignore whitespace */

.                      yyerror("Unknown character");

%%
