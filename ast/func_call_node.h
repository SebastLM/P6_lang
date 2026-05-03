#pragma once
#include <cdk/ast/expression_node.h>
#include <cdk/ast/sequence_node.h>
#include <string>

namespace p6 {
  /**
   * Class for describing function_call nodes.
   */
  class func_call_node: public cdk::expression_node {
      std::string _name;
      cdk::sequence_node * _args;

  public:
      func_call_node (int lineno, std::string *name, 
                          cdk::sequence_node * args):
        cdk::expression_node(lineno), _name(*name), _args(args) {}

  public:
    std::string id() { return _name; }

    cdk::sequence_node *args() { return _args; }

    void accept(basic_ast_visitor *sp, int level) {
      sp->do_func_call_node(this, level);
    }

  };

} // p6
