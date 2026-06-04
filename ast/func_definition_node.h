#pragma once
#include <cdk/ast/basic_node.h>
#include <cdk/ast/sequence_node.h>
#include <cdk/types/basic_type.h>
#include <string>

namespace p6 {

  class func_definition_node : public cdk::basic_node {
    bool _is_public;
    std::shared_ptr<cdk::basic_type> _type; // return type
    std::string _name;
    cdk::sequence_node *_params;
    cdk::basic_node *_block;

  public:
    func_definition_node(int lineno, bool is_public, std::shared_ptr<cdk::basic_type> type,
                        std::string *name, cdk::sequence_node *params,
                        cdk::basic_node *block) :
        cdk::basic_node(lineno), _is_public(is_public), _type(type),
        _name(*name), _params(params), _block(block) {}

  public:
    bool is_public() { return _is_public; }

    std::shared_ptr<cdk::basic_type> type() { return _type; }

    const std::string &name() { return _name; }

    cdk::sequence_node *params() { return _params; }

    cdk::typed_node* param(size_t ax) {
      return dynamic_cast<cdk::typed_node*>(_params->node(ax));
    }

    cdk::basic_node *block() { return _block; }

    void accept(basic_ast_visitor *sp, int level) {
      sp->do_func_definition_node(this, level);
    }
  };

} // p6