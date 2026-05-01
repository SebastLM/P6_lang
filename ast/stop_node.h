#pragma once

#include <cdk/ast/basic_node.h>

namespace p6 {

  class stop_node : public cdk::basic_node {
    int _level;
  
  public:
    stop_node(int lineno, int level = 1) :
      cdk::basic_node(lineno), _level(level) {}
    
    int level() { return _level; } // no need to point to it, like in statements;
                                   // we just want

    void accept(basic_ast_visitor *sp, int level) {sp->do_stop_node(this, level); }

  };

} // p6
