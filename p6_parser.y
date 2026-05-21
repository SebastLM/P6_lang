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

%type <node> instruction program elif_chain global_decl var_decl_global var_decl_local func_decl func_def param block block_contents
%type <sequence> params local_decls instructions expressions types global_decls
%type <expression> expression func_call integer real
%type <lvalue> lval
%type <s> string
%type <type> type

%{
//-- The rules below will be included in yyparse, the main parsing function.
%}
%%

program
  : global_decls tBEGIN block_contents tEND { compiler->ast(new p6::program_node(LINE, new cdk::sequence_node(LINE, $3, new cdk::sequence_node(LINE, $1, new cdk::sequence_node(LINE))))); }
  |              tBEGIN block_contents tEND { compiler->ast(new p6::program_node(LINE, $2)); }
  ;

global_decls :              global_decl  { $$ = new cdk::sequence_node(LINE, $1);     }
             | global_decls global_decl  { $$ = new cdk::sequence_node(LINE, $2, $1); }
             ;

global_decl : func_def         { $$ = $1; }
            | func_decl        { $$ = $1; }
            | var_decl_global  { $$ = $1; }
            ;

var_decl_global : type           tIDENTIFIER                ';' { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, $1, $2, nullptr); }
                | type           tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, $1, $2, $4); }
                | tPUBLIC type   tIDENTIFIER                ';' { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, $2, $3, nullptr); }
                | tPUBLIC type   tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, $2, $3, $5); }
                | tPUBLIC        tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, tPUBLIC, true, nullptr, $2, $4); }
                | tAUTO          tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, tPUBLIC, true, nullptr, $2, $4); }
                | tPUBLIC tAUTO  tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, tPUBLIC, false, nullptr, $3, $5); }
                | tFORWARD type  tIDENTIFIER                ';' { $$ = new p6::var_declaration_node(LINE, tFORWARD, false, $2, $3, nullptr); }
                ;


func_decl : tFORWARD type      '<'       '>' tIDENTIFIER ';'  { $$ = new p6::func_declaration_node(LINE, tFORWARD, $2, $5, new cdk::sequence_node(LINE));                                             }
          | tFORWARD tTYPEVOID '<'       '>' tIDENTIFIER ';'  { $$ = new p6::func_declaration_node(LINE, tFORWARD, cdk::primitive_type::create(0, cdk::TYPE_VOID), $5, new cdk::sequence_node(LINE)); }
          | tFORWARD type      '<' types '>' tIDENTIFIER ';'  { $$ = new p6::func_declaration_node(LINE, tFORWARD, $2, $6, $4);                                                                       }
          | tFORWARD tTYPEVOID '<' types '>' tIDENTIFIER ';'  { $$ = new p6::func_declaration_node(LINE, tFORWARD, cdk::primitive_type::create(0, cdk::TYPE_VOID), $6, $4);                           }
          | tEXTERN  type      '<'       '>' tIDENTIFIER ';'  { $$ = new p6::func_declaration_node(LINE, tEXTERN, $2, $5, new cdk::sequence_node(LINE));                                              }
          | tEXTERN  tTYPEVOID '<'       '>' tIDENTIFIER ';'  { $$ = new p6::func_declaration_node(LINE, tEXTERN, cdk::primitive_type::create(0, cdk::TYPE_VOID), $5, new cdk::sequence_node(LINE));  }
          | tEXTERN  type      '<' types '>' tIDENTIFIER ';'  { $$ = new p6::func_declaration_node(LINE, tEXTERN, $2, $6, $4);                                                                        }
          | tEXTERN  tTYPEVOID '<' types '>' tIDENTIFIER ';'  { $$ = new p6::func_declaration_node(LINE, tEXTERN, cdk::primitive_type::create(0, cdk::TYPE_VOID), $6, $4);                            }
          ;

func_def : tPUBLIC tIDENTIFIER '('        ')' tARROW type      block  { $$ = new p6::func_definition_node(LINE, true, $6, $2, new cdk::sequence_node(LINE), $7);  }
         | tPUBLIC tIDENTIFIER '(' params ')' tARROW type      block  { $$ = new p6::func_definition_node(LINE, true, $7, $2, $4, $8);                            }
         |         tIDENTIFIER '('        ')' tARROW type      block  { $$ = new p6::func_definition_node(LINE, false, $5, $1, new cdk::sequence_node(LINE), $6); }
         |         tIDENTIFIER '(' params ')' tARROW type      block  { $$ = new p6::func_definition_node(LINE, false, $6, $1, $3, $7);                           }
         | tPUBLIC tIDENTIFIER '('        ')' tARROW tTYPEVOID block  { $$ = new p6::func_definition_node(LINE, true, cdk::primitive_type::create(0, cdk::TYPE_VOID), $2, new cdk::sequence_node(LINE), $7);  }
         | tPUBLIC tIDENTIFIER '(' params ')' tARROW tTYPEVOID block  { $$ = new p6::func_definition_node(LINE, true, cdk::primitive_type::create(0, cdk::TYPE_VOID), $2, $4, $8);                            }
         |         tIDENTIFIER '('        ')' tARROW tTYPEVOID block  { $$ = new p6::func_definition_node(LINE, false, cdk::primitive_type::create(0, cdk::TYPE_VOID), $1, new cdk::sequence_node(LINE), $6); }
         |         tIDENTIFIER '(' params ')' tARROW tTYPEVOID block  { $$ = new p6::func_definition_node(LINE, false, cdk::primitive_type::create(0, cdk::TYPE_VOID), $1, $3, $7);                           }
         ;


func_call : tIDENTIFIER '('             ')'  { $$ = new p6::func_call_node(LINE, $1,  new cdk::sequence_node(LINE)); }
          | tIDENTIFIER '(' expressions ')'  { $$ = new p6::func_call_node(LINE, $1, $3);                            }
          ;

params :            param  { $$ = new cdk::sequence_node(LINE, $1);     }
       | params ',' param  { $$ = new cdk::sequence_node(LINE, $3, $1); }
       ;
param : type tIDENTIFIER   { $$ = new p6::var_declaration_node(LINE, false, false, $1, $2, nullptr); }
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

var_decl_local : type  tIDENTIFIER                ';' { $$ = new p6::var_declaration_node(LINE, tPRIVATE, false, $1, $2, nullptr); }
               | type  tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, tPRIVATE, false, $1, $2, $4); }
               | tAUTO tIDENTIFIER '=' expression ';' { $$ = new p6::var_declaration_node(LINE, tPRIVATE, true, nullptr, $2, $4); }
               ;


instructions :              instruction  { $$ = new cdk::sequence_node(LINE, $1);     }
             | instructions instruction  { $$ = new cdk::sequence_node(LINE, $2, $1); }
             ;

instruction : block                                                      { $$ = $1; }
            | expression           ';'                                   { $$ = new p6::evaluation_node(LINE, $1); }
            | expressions tPRINT                                         { $$ = new p6::print_node(LINE, $1, false); }
            | expressions tPRINTNL                                       { $$ = new p6::print_node(LINE, $1, true); }
            | tSTOP                ';'                                   { $$ = new p6::stop_node(LINE); }
            | tSTOP   tINTEGER     ';'                                   { $$ = new p6::stop_node(LINE, $2); }
            | tNEXT                ';'                                   { $$ = new p6::next_node(LINE); }
            | tNEXT   tINTEGER     ';'                                   { $$ = new p6::next_node(LINE, $2); }
            | tRETURN              ';'                                   { $$ = new p6::return_node(LINE); }
            | tRETURN expression   ';'                                   { $$ = new p6::return_node(LINE, $2); }
            | tIF    '(' expression ')' instruction  %prec tIFX          { $$ = new p6::if_node(LINE, $3, $5); }
            | tIF    '(' expression ')' instruction  elif_chain          { $$ = new p6::if_else_node(LINE, $3, $5, $6); }
            | tWHILE '(' expression ')' instruction                      { $$ = new p6::while_node(LINE, $3, $5); }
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

types : type            { $$ = new cdk::sequence_node(LINE); }
      | types ',' type  { $$ = $1;                           }
      ;

type : tTYPEINT               { $$ = cdk::primitive_type::create(4, cdk::TYPE_INT);    }
     | tTYPEREAL              { $$ = cdk::primitive_type::create(8, cdk::TYPE_DOUBLE); }
     | tTYPESTRING            { $$ = cdk::primitive_type::create(4, cdk::TYPE_STRING); }
     | '[' type ']'           { $$ = cdk::reference_type::create(4, $2);               }
     ;

integer : tINTEGER   { $$ = new cdk::balanced3_node(LINE, cdk::balanced3_type::value_type($1)); }
real    : tREAL      { $$ = new cdk::takum3_node(LINE, cdk::takum3_type::value_type($1->c_str())); delete $1; }

string : tSTRING                       { $$ = $1; }
       | string tSTRING                { $$ = $1; $$->append(*$2); delete $2; }
       ;

%%
