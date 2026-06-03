#pragma once

#include "targets/basic_ast_visitor.h"
#include <cdk/ast/all.h>
#include <sstream>
#include <stack>

namespace p6 {

  class frame_size_calculator: public basic_ast_visitor {
    cdk::symbol_table<p6::symbol> &_symtab;
    std::shared_ptr<p6::symbol> _function;

    size_t _localsize;

  public:
    frame_size_calculator(std::shared_ptr<cdk::compiler> compiler, cdk::symbol_table<p6::symbol> &symtab, std::shared_ptr<p6::symbol> func) :
        basic_ast_visitor(compiler), _symtab(symtab), _function(func), _localsize(0) {
    }

  public:
    ~frame_size_calculator();

  public:
    size_t localsize() const {
      return _localsize;
    }

  public:
  #define __IN_VISITOR_HEADER__
  #include ".auto/visitor_decls.h"
  #undef __IN_VISITOR_HEADER__

  };

} // p6

