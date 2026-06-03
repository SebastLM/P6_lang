#pragma once

#include <string>
#include <memory>
#include <cdk/types/basic_type.h>

namespace p6 {

  class symbol {
    std::shared_ptr<cdk::basic_type> _type;
    std::string _name;
    int _offset;

    int _qualifier; // qualifiers: "private", public, forward, extern
    bool _initialized;

  public:
    symbol(std::shared_ptr<cdk::basic_type> type, const std::string &name, int qualifier, bool initialized) :
        _type(type), _name(name), _qualifier(qualifier), _initialized(initialized) {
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
  };

  inline auto make_symbol(int qualifier, std::shared_ptr<cdk::basic_type> type, const std::string &name,
                          bool initialized) {
    return std::make_shared<symbol>(type, name, qualifier, initialized);
  }

} // p6
