#pragma once

#include <cdk/ast/basic_node.h>
#include <cdk/ast/expression_node.h>

namespace p6 {

  /**
   * Class for describing variable declaration nodes.
   */
  class var_declaration_node : public cdk::typed_node {
    int _qualifier;
    bool _is_auto;
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;
    cdk::expression_node* _value;

  public:
    var_declaration_node(int lineno, int qualifier, bool is_auto, std::shared_ptr<cdk::basic_type> type,
                         std::string *name, cdk::expression_node* value) :
        cdk::typed_node(lineno), _qualifier(qualifier), _is_auto(is_auto), _type(type), 
        _name(*name), _value(value) {
      cdk::typed_node::type(type);
    }

  public:
    int qualifier() { return _qualifier; }

    int is_auto() { return _is_auto; }

    std::shared_ptr<cdk::basic_type> type() { return _type; }

    void type(std::shared_ptr<cdk::basic_type> t) noexcept {
      _type = t;
      cdk::typed_node::type(t);
    }
    std::string name() { return _name; }

    cdk::expression_node* value() { return _value; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_var_declaration_node(this, level); }

  };

} // p6
