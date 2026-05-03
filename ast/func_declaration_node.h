#pragma once
#include <cdk/ast/basic_node.h>
#include <cdk/ast/sequence_node.h>
#include <cdk/types/basic_type.h>
#include <string>

namespace p6 {

  class func_declaration_node : public cdk::basic_node {
    bool _is_extern;
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;
    cdk::sequence_node *_params;

  public:
    func_declaration_node(int lineno, bool is_extern,
                            std::shared_ptr<cdk::basic_type> type,
                            std::string *name,
                            cdk::sequence_node *params) :
        cdk::basic_node(lineno), _is_extern(is_extern),
        _type(type), _name(*name), _params(params) {}

  public:
    bool is_extern()  { return _is_extern; }

    std::shared_ptr<cdk::basic_type> type() { return _type; }

    std::string name() { return _name; }
    
    cdk::sequence_node *params() { return _params; }

    void accept(basic_ast_visitor *sp, int level) {
      sp->do_func_declaration_node(this, level);
    }
  };

} // p6