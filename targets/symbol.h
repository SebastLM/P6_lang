#pragma once

#include <string>
#include <memory>
#include <cdk/types/basic_type.h>

namespace p6 {

  class symbol {
    
    int _qualifier; // qualifiers: "private", public, forward, extern
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;
    bool _initialized;
    int _offset;
    bool _isFunc;
    std::vector<std::shared_ptr<cdk::basic_type>> _argument_ts;

  public:
    symbol(int qualifier, std::shared_ptr<cdk::basic_type> type, const std::string &name, bool initialized, bool function) :
        _qualifier(qualifier), _type(type), _name(name), _initialized(initialized), _isFunc(function) {
    }

    virtual ~symbol() {
      // EMPTY
    }

    std::shared_ptr<cdk::basic_type> type() const {
      return _type;
    }
    bool is_typed(cdk::typename_type name) const {
      return _type->name() == name;
    }
    const std::string &name() const {
      return _name;
    }

    int qualifier() const {
      return _qualifier;
    }
    
    bool initialized() const {
      return _initialized;
    }

    int offset() {
      return _offset;
    }

    void setOffset(int offset) {
      _offset = offset;
    }

    bool global() const {
      return _offset == 0;
    }

    bool isFunction() {
      return _isFunc;
    }

    void set_argument_types(const std::vector<std::shared_ptr<cdk::basic_type>> &types) {
      _argument_ts = types;
    }

    std::shared_ptr<cdk::basic_type> argument_type(size_t ax) const {
      return _argument_ts[ax];
    }

    size_t n_of_args() {
      return _argument_ts.size();
    }
  };

  inline auto make_symbol(int qualifier, std::shared_ptr<cdk::basic_type> type, const std::string &name, bool initialized, bool function) {
    return std::make_shared<symbol>(qualifier, type, name, initialized, function);
  }

} // p6
