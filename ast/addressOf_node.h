#pragma once

#include <cdk/ast/expression_node.h>
#include <cdk/ast/lvalue_node.h>

namespace p6 {

    /**
   * Class for describing address nodes (example: "a?").
   */

  class addressOf_node : public cdk::expression_node {
    cdk::lvalue_node *_lvalue;

  public:
    addressOf_node(int lineno, cdk::lvalue_node *lvalue) :
        cdk::expression_node(lineno), _lvalue(lvalue) {}

    cdk::lvalue_node *lvalue() { return _lvalue; }

    void accept(basic_ast_visitor *sp, int level) { 
        sp->do_addressOf_node(this, level); 
    }
  };
}