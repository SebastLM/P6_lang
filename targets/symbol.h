#pragma once

#include <string>
#include <memory>
#include <cdk/types/basic_type.h>

namespace p6 {

  class symbol {

    int _qualifier;
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;

    bool _initialized;
    int _offset;

    int _qualifier; // qualifiers: "private", public, forward, extern
    bool _initialized;

  public:
    symbol(int qualifier, std::shared_ptr<cdk::basic_type> type, const std::string &name, bool initialized) :
        _qualifier(qualifier), _type(type), _name(name), _initialized(initialized) {
    }

    virtual ~symbol() {
      // EMPTY
    }

    int qualifier() const {
      return _qualifier;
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
  };

  inline auto make_symbol(int qualifier, std::shared_ptr<cdk::basic_type> type, const std::string &name, bool initialized) {
    return std::make_shared<symbol>(qualifier, type, name, initialized);
  }

} // p6
