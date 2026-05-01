#pragma once

#include <cdk/ast/expression_node.h>

namespace p6 {

  /**
   * Class for describing print nodes.
   */
  class print_node : public cdk::basic_node {
    cdk::expression_node *_argument;
    bool _newline;

  public:
    print_node(int lineno, cdk::expression_node *argument, bool newline) :
        cdk::basic_node(lineno), _argument(argument), _newline(newline) {
    }

    cdk::expression_node *argument() { return _argument; }
    bool newline() const { return _newline; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_print_node(this, level); }

  };

} // p6
