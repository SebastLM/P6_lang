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
  long long             ll;         /* long long value */ 
  std::string          *s;          /* symbol name or string literal */
  cdk::basic_node      *node;       /* node pointer */
  cdk::sequence_node   *sequence;
  cdk::expression_node *expression; /* expression nodes */
  cdk::lvalue_node     *lvalue;
  std::vector<std::shared_ptr<cdk::basic_type>> *types;
};

%token <i> tINTEGER
%token <s> tIDENTIFIER tSTRING tREAL
%token tWHILE tIF tELIF tPRINT tPRINTNL tINPUT tBEGIN tEND tNEXT tSTOP tRETURN tSIZEOF tTYPEVOID tTYPEINT tTYPEREAL tTYPESTRING tNULL tAUTO tPUBLIC tEXTERN tFORWARD tARROW

%nonassoc tIFX
%nonassoc tELSE tELIF

%right '='
%left tOR
%left tAND
%left tNE tEQ
%left '~'
%left '<' tLE tGE '>'
%left '+' '-'
%left '*' '/' '%'
%nonassoc tUNARY
%nonassoc '[' ']' '(' ')'

%type <node> instruction program elif_chain global_decl decl_global var_decl_local func_def param block block_contents
%type <sequence> params local_decls instructions expressions global_decls file
%type <expression> expression func_call integer real
%type <lvalue> lval
%type <s> string
%type <type> type type_void func_type regular_type void_pointer
%type <types> types

%{
//-- The rules below will be included in yyparse, the main parsing function.
%}
%%

file: global_decls program { compiler->ast(new cdk::sequence_node(LINE, $2, $1)); }
    |              program { compiler->ast(new cdk::sequence_node(LINE, $1)); }
    | global_decls         { compiler->ast(new cdk::sequence_node(LINE, $1)); }
    ;

global_decls :              global_decl  { $$ = new cdk::sequence_node(LINE, $1);     }
             | global_decls global_decl  { $$ = new cdk::sequence_node(LINE, $2, $1); }
             ;

global_decl : func_def         { $$ = $1; }
            | decl_global  { $$ = $1; }
            ;

program : tBEGIN block_contents tEND { $$ = new p6::program_node(LINE, $2); }
        ;

decl_global :              type   tIDENTIFIER                ';' { $$ = new p6::var_declaration_node(LINE, 0, false, $1, $2, nullptr); delete $2; }
                |          type   tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, 0, false, $1, $2, $4);      delete $2; }
                | tPUBLIC  type   tIDENTIFIER                ';' { $$ = new p6::var_declaration_node(LINE, 1, false, $2, $3, nullptr); delete $3; }
                | tPUBLIC  type   tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, 1, false, $2, $3, $5);      delete $3; }
                | tPUBLIC         tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, 1, true, nullptr, $2, $4);  delete $2; }
                |          tAUTO  tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, 0, true, nullptr, $2, $4);  delete $2; }
                | tPUBLIC  tAUTO  tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, 1, false, nullptr, $3, $5); delete $3; }
                | tFORWARD type   tIDENTIFIER                ';' { $$ = new p6::var_declaration_node(LINE, 2, false, $2, $3, nullptr); delete $3; }
                | tEXTERN  type   tIDENTIFIER                ';' { $$ = new p6::var_declaration_node(LINE, 3, false, $2, $3, nullptr); delete $3; }
                ;



type : regular_type { $$ = $1; }
     | void_pointer { $$ = $1; }
     ;

regular_type : tTYPEINT                 { $$ = cdk::primitive_type::create(4, cdk::TYPE_INT);    }
             | tTYPEREAL                { $$ = cdk::primitive_type::create(8, cdk::TYPE_DOUBLE); }
             | tTYPESTRING              { $$ = cdk::primitive_type::create(4, cdk::TYPE_STRING); }
             | func_type                { $$ = $1; }
             | '[' regular_type ']'     { $$ = cdk::reference_type::create(4, $2);               }
             ;

void_pointer : '[' type_void ']'        { $$ = cdk::reference_type::create(4, $2); }
             | '[' void_pointer ']'     { $$ = $2;                                 }
             ;

types : type            { $$ = new std::vector<std::shared_ptr<cdk::basic_type>>(); $$->push_back($1);}
      | types ',' type  { $1->push_back($3); $$ = $1;}
      ;

func_type : type        '<' types '>' { $$ = cdk::functional_type::create(std::vector<std::shared_ptr<cdk::basic_type>>{$1}, *$3); }
          | type_void   '<' types '>' { $$ = cdk::functional_type::create(std::vector<std::shared_ptr<cdk::basic_type>>{$1}, *$3); }
          | type        '<'       '>' { $$ = cdk::functional_type::create(std::vector<std::shared_ptr<cdk::basic_type>>{$1}, std::vector<std::shared_ptr<cdk::basic_type>>{  }); }
          | type_void   '<'       '>' { $$ = cdk::functional_type::create(std::vector<std::shared_ptr<cdk::basic_type>>{$1}, std::vector<std::shared_ptr<cdk::basic_type>>{  }); }
          ;

func_def : tPUBLIC tIDENTIFIER '('        ')' tARROW type      block  { $$ = new p6::func_definition_node(LINE, true, $6, $2, new cdk::sequence_node(LINE), $7);  delete $2; }
         | tPUBLIC tIDENTIFIER '(' params ')' tARROW type      block  { $$ = new p6::func_definition_node(LINE, true, $7, $2, $4, $8);                            delete $2;  }
         |         tIDENTIFIER '('        ')' tARROW type      block  { $$ = new p6::func_definition_node(LINE, false, $5, $1, new cdk::sequence_node(LINE), $6); delete $1; }
         |         tIDENTIFIER '(' params ')' tARROW type      block  { $$ = new p6::func_definition_node(LINE, false, $6, $1, $3, $7);                           delete $1; }
         | tPUBLIC tIDENTIFIER '('        ')' tARROW type_void block  { $$ = new p6::func_definition_node(LINE, true, $6, $2, new cdk::sequence_node(LINE), $7);  delete $2; }
         | tPUBLIC tIDENTIFIER '(' params ')' tARROW type_void block  { $$ = new p6::func_definition_node(LINE, true, $7, $2, $4, $8);                            delete $2; }
         |         tIDENTIFIER '('        ')' tARROW type_void block  { $$ = new p6::func_definition_node(LINE, false, $5, $1, new cdk::sequence_node(LINE), $6); delete $1; }
         |         tIDENTIFIER '(' params ')' tARROW type_void block  { $$ = new p6::func_definition_node(LINE, false, $6, $1, $3, $7);                           delete $1; }
         ;


func_call : tIDENTIFIER '('             ')'  { $$ = new p6::func_call_node(LINE, $1,  new cdk::sequence_node(LINE)); delete $1; }
          | tIDENTIFIER '(' expressions ')'  { $$ = new p6::func_call_node(LINE, $1, $3);                            delete $1; }
          ;

params :            param  { $$ = new cdk::sequence_node(LINE, $1);     }
       | params ',' param  { $$ = new cdk::sequence_node(LINE, $3, $1); }
       ;

param : type tIDENTIFIER   { $$ = new p6::var_declaration_node(LINE, false, false, $1, $2, nullptr); delete $2;}
      ;


block : '{' block_contents '}'   { $$ = $2; }
      ;

block_contents :  /* empty */              { $$ = new p6::block_node(LINE, new cdk::sequence_node(LINE), new cdk::sequence_node(LINE)); }
               | local_decls instructions  { $$ = new p6::block_node(LINE, $1, $2); }
               |             instructions  { $$ = new p6::block_node(LINE, new cdk::sequence_node(LINE), $1); }
               | local_decls               { $$ = new p6::block_node(LINE, $1, new cdk::sequence_node(LINE)); }
               ;


local_decls :             var_decl_local  { $$ = new cdk::sequence_node(LINE, $1);     }
            | local_decls var_decl_local  { $$ = new cdk::sequence_node(LINE, $2, $1); }
            ;

var_decl_local : type  tIDENTIFIER                ';' { $$ = new p6::var_declaration_node(LINE, 0, false, $1, $2, nullptr); delete $2; }
               | type  tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, 0, false, $1, $2, $4);      delete $2; }
               | tAUTO tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, 0, true, nullptr, $2, $4);  delete $2; }
               ;


instructions :              instruction  { $$ = new cdk::sequence_node(LINE, $1);     }
             | instructions instruction  { $$ = new cdk::sequence_node(LINE, $2, $1); }
             ;

instruction : block                                               { $$ = $1; }
            | expression           ';'                            { $$ = new p6::evaluation_node(LINE, $1); }
            | expressions tPRINT                                  { $$ = new p6::print_node(LINE, $1, false); }
            | expressions tPRINTNL                                { $$ = new p6::print_node(LINE, $1, true); }
            | tSTOP                ';'                            { $$ = new p6::stop_node(LINE); }
            | tSTOP   tINTEGER     ';'                            { $$ = new p6::stop_node(LINE, $2); }
            | tNEXT                ';'                            { $$ = new p6::next_node(LINE); }
            | tNEXT   tINTEGER     ';'                            { $$ = new p6::next_node(LINE, $2); }
            | tRETURN              ';'                            { $$ = new p6::return_node(LINE); }
            | tRETURN expression   ';'                            { $$ = new p6::return_node(LINE, $2); }
            | tIF    '(' expression ')' instruction  %prec tIFX   { $$ = new p6::if_node(LINE, $3, $5); }
            | tIF    '(' expression ')' instruction  elif_chain   { $$ = new p6::if_else_node(LINE, $3, $5, $6); }
            | tWHILE '(' expression ')' instruction               { $$ = new p6::while_node(LINE, $3, $5); }
            ;

elif_chain : tELSE                    instruction               { $$ = $2;                                     }
           | tELIF '(' expression ')' instruction  %prec tIFX   { $$ = new p6::if_node(LINE, $3, $5);          }
           | tELIF '(' expression ')' instruction  elif_chain   { $$ = new p6::if_else_node(LINE, $3, $5, $6); }
           ;


expressions :                 expression  { $$ = new cdk::sequence_node(LINE, $1);     }
            | expressions ',' expression  { $$ = new cdk::sequence_node(LINE, $3, $1); }
            ;

expression : integer                     { $$ = $1; }
           | real                        { $$ = $1; }
           | string                      { $$ = new cdk::string_node(LINE, $1); }
           | tNULL                       { $$ = new p6::null_node(LINE); }
           | tINPUT                      { $$ = new p6::input_node(LINE); }
           | tSIZEOF '(' expression ')'  { $$ = new p6::sizeof_node(LINE, $3); }
           | func_call                   { $$ = $1; }
           | '-' expression %prec tUNARY { $$ = new cdk::unary_minus_node(LINE, $2); }
           | '+' expression %prec tUNARY { $$ = new cdk::unary_plus_node(LINE, $2); }
           | '~' expression              { $$ = new cdk::not_node(LINE, $2); }
           | expression '+' expression   { $$ = new cdk::add_node(LINE, $1, $3); }
           | expression '-' expression   { $$ = new cdk::sub_node(LINE, $1, $3); }
           | expression '*' expression   { $$ = new cdk::mul_node(LINE, $1, $3); }
           | expression '/' expression   { $$ = new cdk::div_node(LINE, $1, $3); }
           | expression '%' expression   { $$ = new cdk::mod_node(LINE, $1, $3); }
           | expression '<' expression   { $$ = new cdk::lt_node(LINE, $1, $3); }
           | expression '>' expression   { $$ = new cdk::gt_node(LINE, $1, $3); }
           | expression tGE expression   { $$ = new cdk::ge_node(LINE, $1, $3); }
           | expression tLE expression   { $$ = new cdk::le_node(LINE, $1, $3); }
           | expression tNE expression   { $$ = new cdk::ne_node(LINE, $1, $3); }
           | expression tEQ expression   { $$ = new cdk::eq_node(LINE, $1, $3); }
           | expression tAND expression  { $$ = new cdk::and_node(LINE, $1, $3); }
           | expression tOR expression   { $$ = new cdk::or_node(LINE, $1, $3); }
           | lval                        { $$ = new cdk::rvalue_node(LINE, $1); }
           | lval '?'                    { $$ = new p6::addressOf_node(LINE, $1); }
           | lval '=' expression         { $$ = new cdk::assignment_node(LINE, $1, $3); }
           | '[' expression ']'          { $$ = new p6::alloc_node(LINE, $2); }
           | '(' expression ')'          { $$ = $2; }
           ;

lval : tIDENTIFIER                   { $$ = new cdk::variable_node(LINE, *$1); delete $1; }
     | expression '[' expression ']' { $$ = new p6::index_node(LINE, $1, $3); }
     ;


integer : tINTEGER     { $$ = new cdk::balanced3_node(LINE, cdk::balanced3_type::value_type($1)); }
real    : tREAL        { $$ = new cdk::takum3_node(LINE, cdk::takum3_type::value_type($1->c_str())); delete $1; }

type_void :     tTYPEVOID     { $$ = cdk::primitive_type::create(0, cdk::TYPE_VOID); }
          | '[' type_void ']' { $$ = cdk::reference_type::create(4, $2);             }

string : tSTRING                       { $$ = $1; }
       | string tSTRING                { $$ = $1; $$->append(*$2); delete $2; }
       ;

%%
