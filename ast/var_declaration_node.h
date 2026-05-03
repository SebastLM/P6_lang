#pragma once

#include <cdk/ast/basic_node.h>
#include <cdk/ast/expression_node.h>

namespace p6 {

  /**
   * Class for describing variable declaration nodes.
   */
  class var_declaration_node : public cdk::basic_node {
    bool _is_public; // defines a variable as global
    bool _is_extern; // variable type from outside p6 language
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;
    cdk::expression_node* _value;

  public:
    var_declaration_node(int lineno, bool is_public, bool is_extern, std::shared_ptr<cdk::basic_type> type,
                         std::string *name, cdk::expression_node* value) :
        cdk::basic_node(lineno), _is_public(is_public), _is_extern(is_extern), _type(type), 
        _name(*name), _value(value) {
    }

  public:
    bool is_public() { return _is_public; }

    bool is_extern() { return _is_extern; }

    std::shared_ptr<cdk::basic_type> type() { return _type; }

    std::string name() { return _name; }

    cdk::expression_node* value() { return _value; }

    void accept(basic_ast_visitor *sp, int level) { sp->do_var_declaration_node(this, level); }

  };

} // p6
