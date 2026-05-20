%{
//-- don't change *any* of these: if you do, you'll break the compiler.
#include <algorithm>
#include <memory>
#include <cstring>
#include <cdk/compiler.h>
#include <cdk/types/types.h>
#include ".auto/all_nodes.h"
#define LINE                         compiler->scanner()->lineno()
#define yylex()                      compiler->scanner()->scan()
#define yyerror(compiler, s)         compiler->scanner()->error(s)
//-- don't change *any* of these --- END!
%}

%parse-param {std::shared_ptr<cdk::compiler> compiler}

%union {
  //--- don't change *any* of these: if you do, you'll break the compiler.
  YYSTYPE() : type(cdk::primitive_type::create(0, cdk::TYPE_VOID)) {}
  ~YYSTYPE() {}
  YYSTYPE(const YYSTYPE &other) { *this = other; }
  YYSTYPE& operator=(const YYSTYPE &other) { type = other.type; return *this; }

  std::shared_ptr<cdk::basic_type> type;        /* expression type */
  //-- don't change *any* of these --- END!

  int                   i;          /* integer value */
  std::string          *s;          /* symbol name or string literal */
  cdk::basic_node      *node;       /* node pointer */
  cdk::sequence_node   *sequence;
  cdk::expression_node *expression; /* expression nodes */
  cdk::lvalue_node     *lvalue;
};

%token <i> tINTEGER
%token <s> tIDENTIFIER tSTRING tREAL
%token tWHILE tIF tELIF tPRINT tPRINTNL tINPUT tBEGIN tEND tNEXT tSTOP tRETURN tSIZEOF tTYPEVOID tTYPEINT tTYPEREAL tTYPESTRING tNULL tAUTO tPUBLIC tPRIVATE tEXTERN tFORWARD tARROW

%nonassoc tIFX
%nonassoc tELSE

%right '='
%left tGE tLE tEQ tNE tAND tOR '>' '<'
%left '+' '-'
%left '*' '/' '%'
%nonassoc tUNARY

%type <node> stmt elif_chain program declarationGlobal var_decl_global var_decl_local func_decl func_def param block
%type <sequence> decls_global list types params stmts exprs
%type <expression> expr func_call
%type <lvalue> lval
%type <s> string
%type <type> type

%{
//-- The rules below will be included in yyparse, the main parsing function.
%}
%%

program : decls_global tBEGIN list tEND { compiler->ast(new p6::program_node(LINE, $3)); }
        | tBEGIN list tEND { compiler->ast(new p6::program_node(LINE, $2)); }
        ;

decls_global : declarationGlobal        { }
          | decls_global declarationGlobal  { }
          ;

list : stmt      { $$ = new cdk::sequence_node(LINE, $1); }
     | list stmt { $$ = new cdk::sequence_node(LINE, $2, $1); }
     ;


declarationGlobal : func_def              { $$ = $1; }
                  | func_decl ';'         { $$ = $1; }
                  | var_decl_global ';'   { $$ = $1; }
                  ;


func_def : tPUBLIC tIDENTIFIER '('  ')' tARROW type block         { $$ = new p6::func_definition_node(LINE, true, $6, $2, new cdk::sequence_node(LINE), $7); }
         | tIDENTIFIER '('  ')' tARROW type block                 { $$ = new p6::func_definition_node(LINE, false, $5, $1, new cdk::sequence_node(LINE), $6); }
         | tPUBLIC tIDENTIFIER '(' params ')' tARROW type block   { $$ = new p6::func_definition_node(LINE, true, $7, $2, $4, $8); }
         | tIDENTIFIER '(' params ')' tARROW type block           { $$ = new p6::func_definition_node(LINE, false, $6, $1, $3, $7); }
         ;


func_decl : tFORWARD type '<' '>' tIDENTIFIER               { $$ = new p6::func_declaration_node(LINE, tFORWARD, $2, $5, new cdk::sequence_node(LINE)); }
          | tFORWARD tTYPEVOID '<' '>' tIDENTIFIER          { $$ = new p6::func_declaration_node(LINE, tFORWARD, cdk::primitive_type::create(0, cdk::TYPE_VOID), $5, new cdk::sequence_node(LINE)); }
          | tFORWARD type '<' types '>' tIDENTIFIER         { $$ = new p6::func_declaration_node(LINE, tFORWARD, $2, $6, $4); }
          | tFORWARD tTYPEVOID '<' types '>' tIDENTIFIER    { $$ = new p6::func_declaration_node(LINE, tFORWARD, cdk::primitive_type::create(0, cdk::TYPE_VOID), $6, $4); }
          | tEXTERN type '<' '>' tIDENTIFIER                { $$ = new p6::func_declaration_node(LINE, tEXTERN, $2, $5, new cdk::sequence_node(LINE)); }
          | tEXTERN tTYPEVOID '<' '>' tIDENTIFIER           { $$ = new p6::func_declaration_node(LINE, tEXTERN, cdk::primitive_type::create(0, cdk::TYPE_VOID), $5, new cdk::sequence_node(LINE)); }
          | tEXTERN type '<' types '>' tIDENTIFIER          { $$ = new p6::func_declaration_node(LINE, tEXTERN, $2, $6, $4); }
          | tEXTERN tTYPEVOID '<' types '>' tIDENTIFIER     { $$ = new p6::func_declaration_node(LINE, tEXTERN, cdk::primitive_type::create(0, cdk::TYPE_VOID), $6, $4); }
          ;

func_call : tIDENTIFIER '('  ')'              { $$ = new p6::func_call_node(LINE, $1,  new cdk::sequence_node(LINE));}
          | tIDENTIFIER '(' exprs ')'         { $$ = new p6::func_call_node(LINE, $1, $3);}
          ;

var_decl_local : type tIDENTIFIER                     { $$ = new p6::var_declaration_node(LINE, tPRIVATE, false, $1, $2, nullptr); }
               | type tIDENTIFIER '=' expr            { $$ = new p6::var_declaration_node(LINE, tPRIVATE, false, $1, $2, $4); }
               | tAUTO tIDENTIFIER '=' expr           { $$ = new p6::var_declaration_node(LINE, tPRIVATE, true, nullptr, $2, $4); }
               | tIDENTIFIER '=' expr                 { $$ = new p6::var_declaration_node(LINE, tPUBLIC, true, nullptr, $1, $3); }
               | tPUBLIC tIDENTIFIER '=' expr         { $$ = new p6::var_declaration_node(LINE, tPUBLIC, true, nullptr, $2, $4); }
               | tPUBLIC tAUTO tIDENTIFIER '=' expr   { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, nullptr, $3, $5); }
               ;


var_decl_global : type tIDENTIFIER                     { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, $1, $2, nullptr); }
                | type tIDENTIFIER '=' expr            { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, $1, $2, $4); }
                | tPUBLIC type tIDENTIFIER             { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, $2, $3, nullptr); }
                | tPUBLIC type tIDENTIFIER '=' expr    { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, $2, $3, $5); }
                | tIDENTIFIER '=' expr                 { $$ = new p6::var_declaration_node(LINE, tPUBLIC, true, nullptr, $1, $3); }
                | tPUBLIC tIDENTIFIER '=' expr         { $$ = new p6::var_declaration_node(LINE, tPUBLIC, true, nullptr, $2, $4); }
                | tAUTO tIDENTIFIER '=' expr           { $$ = new p6::var_declaration_node(LINE, tPUBLIC, true, nullptr, $2, $4); }
                | tPUBLIC tAUTO tIDENTIFIER '=' expr   { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, nullptr, $3, $5); }
                | tFORWARD type tIDENTIFIER            { $$ = new p6::var_declaration_node(LINE, tFORWARD, false, $2, $3, nullptr); }
                ;


block : '{' '}'                { $$ = new p6::block_node(LINE, new cdk::sequence_node(LINE), new cdk::sequence_node(LINE)); }
      | '{' stmts '}'          { $$ = new p6::block_node(LINE, new cdk::sequence_node(LINE), $2); }
      ;


stmts : stmt              { $$ = new cdk::sequence_node(LINE, $1); }
      | stmts stmt        { $$ = new cdk::sequence_node(LINE, $2, $1); }
      ;


params : param             { $$ = new cdk::sequence_node(LINE, $1); }
       | params ',' param  { $$ = new cdk::sequence_node(LINE, $3, $1); }
       ;

param : type tIDENTIFIER   { $$ = new p6::var_declaration_node(LINE, false, false, $1, $2, nullptr); }
      ;


types
     : type            { $$ = new cdk::sequence_node(LINE); /* placeholder */ }
     | types ',' type  { $$ = $1; /* placeholder */ }
     ;


type : tTYPEINT               { $$ = cdk::primitive_type::create(4, cdk::TYPE_INT); }
     | tTYPEREAL              { $$ = cdk::primitive_type::create(8, cdk::TYPE_DOUBLE); }
     | tTYPESTRING            { $$ = cdk::primitive_type::create(4, cdk::TYPE_STRING); }
     | tTYPEVOID              { $$ = cdk::primitive_type::create(0, cdk::TYPE_VOID); }
     | '[' type ']'           { $$ = cdk::reference_type::create(4, $2); }
     ;



stmt : expr ';'                         { $$ = new p6::evaluation_node(LINE, $1); }
     | exprs tPRINT                     { $$ = new p6::print_node(LINE, $1, false); }
     | exprs tPRINTNL                   { $$ = new p6::print_node(LINE, $1, true); }
     | tNEXT ';'                        { $$ = new p6::next_node(LINE); }
     | tNEXT tINTEGER ';'               { $$ = new p6::next_node(LINE, $2); }
     | tSTOP ';'                        { $$ = new p6::stop_node(LINE); }
     | tSTOP tINTEGER ';'               { $$ = new p6::stop_node(LINE, $2); }
     | tRETURN ';'                      { $$ = new p6::return_node(LINE); }
     | tRETURN expr ';'                 { $$ = new p6::return_node(LINE, $2); }
     | tWHILE '(' expr ')' stmt         { $$ = new p6::while_node(LINE, $3, $5); }
     | tIF '(' expr ')' stmt %prec tIFX { $$ = new p6::if_node(LINE, $3, $5); }
     | tIF '(' expr ')' stmt elif_chain { $$ = new p6::if_else_node(LINE, $3, $5, $6); }
     | '{' list '}'                     { $$ = $2; }
     | var_decl_local ';'               { $$ = $1; }
     ;

elif_chain : tELSE stmt                           { $$ = $2; }
           | tELIF '(' expr ')' stmt              { $$ = new p6::if_node(LINE, $3, $5);  }
           | tELIF '(' expr ')' stmt elif_chain   { $$ = new p6::if_else_node(LINE, $3, $5, $6); }
           ;

exprs  : expr                { $$ = new cdk::sequence_node(LINE, $1);}
       | exprs ',' expr      { $$ = new cdk::sequence_node(LINE, $3, $1);}
       ;


expr : tINTEGER              { $$ = new cdk::integer_node(LINE, $1); }
     | tREAL                 { $$ = new cdk::takum3_node(LINE, cdk::takum3_type::value_type($1->c_str())); delete $1; }
     | tINPUT                { $$ = new p6::input_node(LINE); }
     | string                { $$ = new cdk::string_node(LINE, $1); }
     | tNULL                 { $$ = new p6::null_node(LINE); }
     | tSIZEOF '(' expr ')'  { $$ = new p6::sizeof_node(LINE, $3); }
     | '[' expr ']'          { $$ = new p6::alloc_node(LINE, $2); }
     | lval '?'              { $$ = new p6::addressOf_node(LINE, $1); }
     | '-' expr %prec tUNARY { $$ = new cdk::unary_minus_node(LINE, $2); }
     | '+' expr %prec tUNARY { $$ = new cdk::unary_plus_node(LINE, $2); }
     | '~' expr              { $$ = new cdk::not_node(LINE, $2); }
     | expr '+' expr         { $$ = new cdk::add_node(LINE, $1, $3); }
     | expr '-' expr         { $$ = new cdk::sub_node(LINE, $1, $3); }
     | expr '*' expr         { $$ = new cdk::mul_node(LINE, $1, $3); }
     | expr '/' expr         { $$ = new cdk::div_node(LINE, $1, $3); }
     | expr '%' expr         { $$ = new cdk::mod_node(LINE, $1, $3); }
     | expr '<' expr         { $$ = new cdk::lt_node(LINE, $1, $3); }
     | expr '>' expr         { $$ = new cdk::gt_node(LINE, $1, $3); }
     | expr tGE expr         { $$ = new cdk::ge_node(LINE, $1, $3); }
     | expr tLE expr         { $$ = new cdk::le_node(LINE, $1, $3); }
     | expr tNE expr         { $$ = new cdk::ne_node(LINE, $1, $3); }
     | expr tEQ expr         { $$ = new cdk::eq_node(LINE, $1, $3); }
     | expr tAND expr        { $$ = new cdk::and_node(LINE, $1, $3); }
     | expr tOR expr        { $$ = new cdk::or_node(LINE, $1, $3); }
     | '(' expr ')'          { $$ = $2; }
     | lval                  { $$ = new cdk::rvalue_node(LINE, $1); }
     | lval '=' expr         { $$ = new cdk::assignment_node(LINE, $1, $3); }
     | func_call             { $$ = $1; }
     ;

lval : tIDENTIFIER                 { $$ = new cdk::variable_node(LINE, *$1); delete $1; }
     | lval '[' expr ']'           { $$ = new p6::index_node(LINE, new cdk::rvalue_node(LINE, $1), $3); }
     | '(' expr ')' '[' expr ']'   { $$ = new p6::index_node(LINE, $2, $5); }
     ;

string : string tSTRING      { $$ = new std::string(*$1 + *$2); }
       | tSTRING             { $$ = $1;}
       ;

%%