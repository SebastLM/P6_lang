#include <string>
#include "targets/type_checker.h"
#include ".auto/all_nodes.h"  // automatically generated
#include <cdk/types/primitive_type.h>
#include <cdk/types/structured_type.h>
#define ASSERT_UNSPEC { if (node->type() != nullptr && !node->is_typed(cdk::TYPE_UNSPEC)) return; }

//---------------------------------------------------------------------------

// HELPER

bool is_int(std::shared_ptr<cdk::basic_type> type) {
  return type->name() == cdk::TYPE_BALANCED3;
}

bool is_real(std::shared_ptr<cdk::basic_type> type) {
  return type->name() == cdk::TYPE_TAKUM3;
}

bool is_numeric(std::shared_ptr<cdk::basic_type> type) {
  return is_int(type) || is_real(type);
}

bool is_pointer(std::shared_ptr<cdk::basic_type> type) {
  return type && type->name() == cdk::TYPE_POINTER;
}

bool int_op(cdk::binary_operation_node *const node) {

  bool l_type_int = is_int(node->left()->type());

  bool r_type_int = is_int(node->right()->type());

  return (l_type_int && r_type_int);
}

bool real_op(cdk::binary_operation_node *const node) {
  bool l_type_real = is_real(node->left()->type());

  bool r_type_real = is_real(node->right()->type());

  bool pointer = is_pointer(node->left()->type()) ||
                 is_pointer(node->right()->type());

  return (!pointer && (l_type_real || r_type_real));
}

bool pointer_op(cdk::binary_operation_node *const node) {
  bool l_type_int = node->left()->is_typed(cdk::TYPE_BALANCED3);

  bool l_type_pointer = node->left()->is_typed(cdk::TYPE_POINTER);
    
  bool r_type_int = node->right()->is_typed(cdk::TYPE_BALANCED3);

  bool r_type_pointer = node->right()->is_typed(cdk::TYPE_POINTER);

  return ((l_type_int && r_type_pointer) || (l_type_pointer && r_type_int));
}

bool is_void_pointer(std::shared_ptr<cdk::basic_type> type) {
  if (!type || type->name() != cdk::TYPE_POINTER)
    return false;
    
  auto ref = cdk::reference_type::cast(type)->referenced();
  if (ref == nullptr || ref->name() == cdk::TYPE_VOID)
    return true;
    
  return is_void_pointer(ref);
}

bool compatible_pointers(std::shared_ptr<cdk::basic_type> l, std::shared_ptr<cdk::basic_type> r) {

  if (is_void_pointer(l) || is_void_pointer(r))
    return true;

  auto lp = cdk::reference_type::cast(l);
  auto rp = cdk::reference_type::cast(r);

  if (!lp || !rp)
    return false;

  auto lref = lp->referenced();
  auto rref = rp->referenced();

  // recursive compatibility
  if (lref->name() != rref->name())
    return false;

  // nested pointers
  if (lref->name() == cdk::TYPE_POINTER)
    return compatible_pointers(lref, rref);

  return true;
}

bool compatible_types(std::shared_ptr<cdk::basic_type> l, std::shared_ptr<cdk::basic_type> r);

bool compatible_functions(std::shared_ptr<cdk::basic_type> l, std::shared_ptr<cdk::basic_type> r) {

  auto lf = cdk::functional_type::cast(l);
  auto rf = cdk::functional_type::cast(r);

  if (!lf || !rf)
    return false;

  if (lf->input_length() != rf->input_length())
    return false;

  if (lf->output_length() != rf->output_length())
    return false;

  for (size_t i = 0; i < lf->input_length(); ++i) {
    if (!compatible_types(lf->input(i), rf->input(i)))
      return false;
  }

  for (size_t i = 0; i < lf->output_length(); ++i) {
    if (!compatible_types(lf->output(i), rf->output(i)))
      return false;
  }

  return true;
}

bool compatible_types(std::shared_ptr<cdk::basic_type> l, std::shared_ptr<cdk::basic_type> r) {

  // exact same primitive type
  if (l->name() == r->name()) {

    // pointer subtype checking
    if (l->name() == cdk::TYPE_POINTER)
      return compatible_pointers(l, r);

    // functional subtype checking
    if (l->name() == cdk::TYPE_FUNCTIONAL)
      return compatible_functions(l, r);

    return true;
  }

  // int -> real promotion
  if (is_real(l) && is_int(r))
    return true;

  return false;
}

//---------------------------------------------------------------------------

// UNARY


void p6::type_checker::processUnaryExpression(cdk::unary_operation_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->argument()->accept(this, lvl + 2);

  if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    node->type(cdk::balanced3_type::create());

  } else if(node->argument()->is_typed(cdk::TYPE_TAKUM3)){
    node->type(cdk::takum3_type::create());

  } else {
    throw std::string("wrong type in argument of unary expression");
  }
}

void p6::type_checker::do_unary_minus_node(cdk::unary_minus_node *const node, int lvl) {
  processUnaryExpression(node, lvl);
}

void p6::type_checker::do_unary_plus_node(cdk::unary_plus_node *const node, int lvl) {
  processUnaryExpression(node, lvl);
}


//---------------------------------------------------------------------------

// ARITHMETIC


void p6::type_checker::processBinaryExpression(cdk::binary_operation_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);

  if (!(node->left()->is_typed(cdk::TYPE_BALANCED3))
      && !(node->left()->is_typed(cdk::TYPE_TAKUM3))
      && !(node->left()->is_typed(cdk::TYPE_POINTER))
      && !(node->left()->is_typed(cdk::TYPE_FUNCTIONAL)))  {
        throw std::string("wrong type in left argument of binary expression");
  }
  if (!(node->right()->is_typed(cdk::TYPE_BALANCED3))
      && !(node->right()->is_typed(cdk::TYPE_TAKUM3))
      && !node->right()->is_typed(cdk::TYPE_POINTER)
      && !(node->right()->is_typed(cdk::TYPE_FUNCTIONAL)))  {
        throw std::string("wrong type in right argument of binary expression");
  }
}

void p6::type_checker::processBinaryAdditiveExpression(cdk::binary_operation_node *const node, int lvl, bool subtraction) {
  ASSERT_UNSPEC;
  processBinaryExpression(node, lvl);

  if (real_op(node)) {
    // real real | int real
    node->type(cdk::takum3_type::create());

  } else if (pointer_op(node)) {

    auto lt = node->left()->type();
    auto rt = node->right()->type();

    auto lp = cdk::reference_type::cast(lt);
    auto rp = cdk::reference_type::cast(rt);

    auto ptr = lp ? lp : rp;

    if (!ptr) {
      throw std::string("expected pointer type");
    }

    node->type(ptr);
  } else if (subtraction && (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_POINTER))) {
    // point point
    if (!compatible_pointers(node->left()->type(), node->right()->type())) {
      throw std::string(
        std::string("Invalid operation types: ") + node->left()->type()->to_string() +
                                          " - " + node->right()->type()->to_string()
      );
    }

    node->type(cdk::balanced3_type::create());

  } else if (int_op(node)) {
    // int int
    node->type(cdk::balanced3_type::create());

  } else {
    std::string operation = subtraction ? " - " : " + ";
    throw std::string(
      std::string("Invalid operation types: ") + node->left()->type()->to_string() +
                                        operation + node->right()->type()->to_string()
    );
  }
}

void p6::type_checker::processBinaryMulExpression(cdk::binary_operation_node *const node, int lvl, bool mod) {
  ASSERT_UNSPEC;
  processBinaryExpression(node, lvl);

  if (!mod && real_op(node)) {
    node->type(cdk::takum3_type::create());
  } else if (int_op(node)) {
    node->type(cdk::balanced3_type::create());
  } else {
    throw std::string(
      std::string("Invalid multiplicative operation types: ") + node->left()->type()->to_string() +
                                                          " " + node->right()->type()->to_string()
    );
  }
}



void p6::type_checker::do_add_node(cdk::add_node *const node, int lvl) {
  processBinaryAdditiveExpression(node, lvl, false);
}

void p6::type_checker::do_sub_node(cdk::sub_node *const node, int lvl) {
  processBinaryAdditiveExpression(node, lvl, true);
}

void p6::type_checker::do_mul_node(cdk::mul_node *const node, int lvl) {
  processBinaryMulExpression(node, lvl, false);
}

void p6::type_checker::do_div_node(cdk::div_node *const node, int lvl) {
  processBinaryMulExpression(node, lvl, false);
}

void p6::type_checker::do_mod_node(cdk::mod_node *const node, int lvl) {
  processBinaryMulExpression(node, lvl, true);
}


//---------------------------------------------------------------------------

// COMPARISONS


void p6::type_checker::processBinaryCompareExpression(cdk::binary_operation_node *const node, int lvl) {
  ASSERT_UNSPEC;
  processBinaryExpression(node, lvl);

  if (real_op(node) || int_op(node)) {
    node->type(cdk::balanced3_type::create());  
  } else {
    throw std::string(
      std::string("Invalid comparative operation types: ") + node->left()->type()->to_string() +
                                                       " " + node->right()->type()->to_string()
    );
  }
}

void p6::type_checker::processBinaryEqualityExpression(cdk::binary_operation_node *const node, int lvl) {
  ASSERT_UNSPEC;
  processBinaryExpression(node, lvl);

  if (real_op(node) || int_op(node) || (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_POINTER))) {
    node->type(cdk::primitive_type::create(16, cdk::TYPE_BALANCED3));
  } else {
    throw std::string(
      std::string("Invalid equality operation types: ") + node->left()->type()->to_string() +
                                                    " " + node->right()->type()->to_string()
    );
  }
}


void p6::type_checker::do_lt_node(cdk::lt_node *const node, int lvl) {
  processBinaryCompareExpression(node, lvl);
}

void p6::type_checker::do_le_node(cdk::le_node *const node, int lvl) {
  processBinaryCompareExpression(node, lvl);
}

void p6::type_checker::do_ge_node(cdk::ge_node *const node, int lvl) {
  processBinaryCompareExpression(node, lvl);
}

void p6::type_checker::do_gt_node(cdk::gt_node *const node, int lvl) {
  processBinaryCompareExpression(node, lvl);
}

void p6::type_checker::do_ne_node(cdk::ne_node *const node, int lvl) {
  processBinaryEqualityExpression(node, lvl);
}

void p6::type_checker::do_eq_node(cdk::eq_node *const node, int lvl) {
  processBinaryEqualityExpression(node, lvl);
}


// LOGICAL


void p6::type_checker::do_not_node(cdk::not_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->argument()->accept(this, lvl + 2);
  if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    node->type(cdk::balanced3_type::create());
  } else if (node->argument()->is_typed(cdk::TYPE_UNSPEC)) {
    node->type(cdk::balanced3_type::create());
    node->argument()->type(cdk::balanced3_type::create());
  } else {
    throw std::string("wrong type in unary logical expression");
  }
}

void p6::type_checker::do_and_node(cdk::and_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  
  if (int_op(node))
    node->type(cdk::balanced3_type::create());
  else throw std::string("wrong type in 'and' logical expression");
}

void p6::type_checker::do_or_node(cdk::or_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);

  if (int_op(node))
    node->type(cdk::balanced3_type::create());
  else throw std::string("wrong type in 'and' logical expression");
}


//---------------------------------------------------------------------------


void p6::type_checker::do_program_node(p6::program_node *const node, int lvl) {
  _symtab.push();
  node->statements()->accept(this, lvl);
  _symtab.pop();
}

void p6::type_checker::do_block_node(p6::block_node * const node, int lvl) {
  if (node->declarations())
    node->declarations()->accept(this, lvl);
  if (node->instructions())
    node->instructions()->accept(this, lvl);
}

void p6::type_checker::do_sequence_node(cdk::sequence_node *const node, int lvl) {
  for (size_t i = 0; i < node->size(); i++)
    node->node(i)->accept(this, lvl);
}

void p6::type_checker::do_evaluation_node(p6::evaluation_node *const node, int lvl) {
  node->argument()->accept(this, lvl + 2);
}


//---------------------------------------------------------------------------


void p6::type_checker::do_addressOf_node(p6::addressOf_node * const node, int lvl) {
  ASSERT_UNSPEC;
  node->lvalue()->accept(this, lvl + 2);
  node->type(cdk::reference_type::create(4, node->lvalue()->type()));
}

void p6::type_checker::do_index_node(p6::index_node * const node, int lvl) {
  ASSERT_UNSPEC;
  std::shared_ptr < cdk::reference_type > btype;

  // Check base
  if (node->base()) {
    node->base()->accept(this, lvl + 2);
    btype = cdk::reference_type::cast(node->base()->type());
    if (!node->base()->is_typed(cdk::TYPE_POINTER)) throw std::string("pointer expression expected in index left-value");
  }

  // Check index
  node->index()->accept(this, lvl + 2);

  if (!node->index()->is_typed(cdk::TYPE_BALANCED3)) {
    throw std::string("array index must be integer (BALANCED3)");
  }

  node->type(btype->referenced());
}

void p6::type_checker::do_alloc_node(p6::alloc_node * const node, int lvl) {
  node->argument()->accept(this, lvl + 2);
  if (!node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    throw std::string("BALANCED3 expression expected in allocation expression");
  }
  node->type(cdk::reference_type::create(4, nullptr));
}

void p6::type_checker::do_sizeof_node(p6::sizeof_node * const node, int lvl) {
  ASSERT_UNSPEC;
  node->argument()->accept(this, lvl + 2);
  node->type(cdk::balanced3_type::create());
}


//---------------------------------------------------------------------------

// VARIABLE / FUNCTION


void p6::type_checker::do_func_definition_node(p6::func_definition_node * const node, int lvl) {
  
  std::string name = node->name();
  int is_public = node->is_public() ? 1 : 0;

  std::vector<std::shared_ptr<cdk::basic_type>> input_types;
  std::vector<std::shared_ptr<cdk::basic_type>> output_type;

  for (size_t ax = 0; ax < node->params()->size(); ax++){
    input_types.push_back(node->param(ax)->type());
  }
  output_type.push_back(node->type());

  auto func_type = cdk::functional_type::create(input_types, output_type);

  auto function = p6::make_symbol(is_public, func_type, name, false, true);

  auto old_function = _function; // for chained functions
  _function = function;

  _symtab.push();
  node->params()->accept(this, lvl + 2);
  node->block()->accept(this, lvl + 2);
  _symtab.pop();

  // build vector that will be stored in the function symbol
  std::vector<std::shared_ptr<cdk::basic_type>> arg_types;
  for (size_t ax = 0; ax < node->params()->size(); ax++){
    arg_types.push_back(node->param(ax)->type());
  }

  function->set_argument_types(arg_types);

  std::shared_ptr<p6::symbol> previous = _symtab.find(function->name());

  if (previous) {
    if (previous->qualifier() == 2) {
      _symtab.replace(function->name(), function);
      _parent->set_new_symbol(function);
    } else {
      throw std::string("conflicting definition for '" + function->name() + "'");
    }

  } else {
    _symtab.insert(function->name(), function);
    _parent->set_new_symbol(function);
  }
  _function = old_function;
}


void p6::type_checker::do_func_call_node(p6::func_call_node * const node, int lvl) {

  const std::string id = node->id();
  auto symbol = _symtab.find(id);
  if (symbol == nullptr) throw std::string("symbol '" + id + "' he");
  if (!symbol->isFunction()) throw std::string("symbol '" + id + "' is not a function");

  auto ftype = cdk::functional_type::cast(symbol->type());

  node->type(ftype->output(0));

  // verificar que o numero de args e igual,
  if (node->args()->size() == symbol->n_of_args()) {
    node->args()->accept(this, lvl + 4);
    for (size_t argX = 0; argX < node->args()->size(); argX++) {
      cdk::typed_node *nodeX = dynamic_cast<cdk::typed_node*>(node->args()->node(argX));
      if (nodeX->type() == symbol->argument_type(argX)) continue;
      
      cdk::typename_type name = symbol->argument_type(argX)->name();
      // allow for double <--> int conversions
      if ((name == cdk::TYPE_BALANCED3 &&  nodeX->type()->name() == cdk::TYPE_TAKUM3) || (name == cdk::TYPE_TAKUM3  &&  nodeX->type()->name() == cdk::TYPE_BALANCED3)) 
        continue;
      
      throw std::string("type mismatch for argument " + std::to_string(argX + 1) + " of '" + id + "'");
    }

  } else {
    throw std::string(
        "number of arguments in call (" + std::to_string(node->args()->size()) + ") must match declaration ("
            + std::to_string(symbol->n_of_args()) + ")");
  }

}

void p6::type_checker::do_var_declaration_node(p6::var_declaration_node * const node, int lvl) {
  // infer auto type
  
  if(node->is_auto()){
    if(node->value()) {
      node->value()->accept(this, lvl + 2);
      node->type(node->value()->type());
    } else {
      throw std::string("variable with auto type needs to be initialized");
    }
  } else if (node->value()) {

  // initializer validation
    node->value()->accept(this, lvl + 2);


    if (node->value()->is_typed(cdk::TYPE_UNSPEC)) {
      node->value()->type(node->type());
    }

    if (!compatible_types(node->type(), node->value()->type())) {

      throw std::string(
        "wrong type for initializer: expected '" +
        node->type()->to_string() +
        "' but got '" +
        node->value()->type()->to_string() +
        "'"
      );
    } else {
      if (node->type()->name() == cdk::TYPE_POINTER) {
        auto rp = cdk::reference_type::cast(node->value()->type());
        auto lp = cdk::reference_type::cast(node->type());
        if (rp->referenced() == nullptr) {
          node->value()->type(lp->referenced());
        }
      }
    }
  }

  // insert symbol
  const std::string &id = node->name();
  std::shared_ptr<p6::symbol> symbol;
  if (node->type()->name() == cdk::TYPE_FUNCTIONAL) { // if its a function declaration 
    symbol = p6::make_symbol(node->qualifier(), node->type(), id, (bool)node->value(), true);
  
    auto func_types = cdk::functional_type::cast(node->type()); // converting to functionaly type
    std::shared_ptr<cdk::structured_type> input_struct = func_types->input(); // obtaining function input
    
    // vector that will store function expected input types
    if (input_struct) {
      symbol->set_argument_types(input_struct->components());
    }

  } else {
    // var declaration
    symbol = p6::make_symbol(node->qualifier(), node->type(), id, (bool)node->value(), false); 
  }

  if (_symtab.insert(id, symbol)) {
    _parent->set_new_symbol(symbol);

  } else {
    throw std::string("variable '" + id + "' redeclared");
  }
}

void p6::type_checker::do_variable_node(cdk::variable_node *const node, int lvl) {
  ASSERT_UNSPEC;
  const std::string &id = node->name();
  std::shared_ptr<p6::symbol> symbol = _symtab.find(id);

  if (symbol != nullptr) {
    node->type(symbol->type());
  } else {
    throw id;
  }
}

void p6::type_checker::do_assignment_node(cdk::assignment_node *const node, int lvl) {
  ASSERT_UNSPEC;
  
  node->lvalue()->accept(this, lvl);
  node->rvalue()->accept(this, lvl + 2);

  if (node->rvalue()->is_typed(cdk::TYPE_UNSPEC)) {

    node->rvalue()->type(node->lvalue()->type());
  }

  if (!compatible_types(node->lvalue()->type(), node->rvalue()->type())) {
    throw std::string("Incompatible types in assignment expression");
  }

  node->type(node->lvalue()->type());

  node->lvalue()->accept(this, lvl);

  auto ltype = node->lvalue()->type();
  if (!ltype)
    throw std::string("invalid lvalue in assignment");

  node->rvalue()->accept(this, lvl + 2);

  auto rtype = node->rvalue()->type();
  if (!rtype)
    throw std::string("invalid rvalue in assignment");

  if (!compatible_types(ltype, rtype)) {
    throw std::string(
      "type mismatch in assignment: cannot assign '" +
      rtype->to_string() +
      "' to '" +
      ltype->to_string() +
      "'"
    );
  } else {
    if (node->lvalue()->type()->name() == cdk::TYPE_POINTER) {
      auto lp = cdk::reference_type::cast(node->lvalue()->type());
      auto rp = cdk::reference_type::cast(node->rvalue()->type());

      if (rp->referenced() == nullptr) {
        node->rvalue()->type(lp->referenced());
      }
    }
  }

  node->type(ltype);
}

void p6::type_checker::do_rvalue_node(cdk::rvalue_node *const node, int lvl) {
  ASSERT_UNSPEC;
  try {
    node->lvalue()->accept(this, lvl);
    node->type(node->lvalue()->type());
  } catch (const std::string &id) {
    throw "undeclared variable '" + id + "'";
  }
}


//---------------------------------------------------------------------------

// INPUT/OUTPUT

void p6::type_checker::do_print_node(p6::print_node *const node, int lvl) {
  for (size_t i = 0; i < node->arguments()->size(); ++i) {
    auto arg = dynamic_cast<cdk::expression_node*>(node->arguments()->node(i));
    arg->accept(this, lvl);

    if (arg->is_typed(cdk::TYPE_FUNCTIONAL)) {
      auto ftype = cdk::functional_type::cast(arg->type());
      arg->type(ftype->output(0));
    }
  }
}

void p6::type_checker::do_input_node(p6::input_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(0, cdk::TYPE_UNSPEC));
}


//---------------------------------------------------------------------------

// CONTROL FLOW


void p6::type_checker::do_while_node(p6::while_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
  if (!node->condition()->is_typed(cdk::TYPE_BALANCED3)) {
    throw std::string(
      std::string("Expected BALANCED3 condition got: ") + node->condition()->type()->to_string()
    );
  }
}

void p6::type_checker::do_if_node(p6::if_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
  if (!node->condition()->is_typed(cdk::TYPE_BALANCED3)) {
    throw std::string(
      std::string("Expected BALANCED3 condition got: ") + node->condition()->type()->to_string()
    );
  }
}

void p6::type_checker::do_if_else_node(p6::if_else_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
  if (!node->condition()->is_typed(cdk::TYPE_BALANCED3)) {
    throw std::string(
      std::string("Expected BALANCED3 condition got: ") + node->condition()->type()->to_string()
    );
  }
}


void p6::type_checker::do_next_node(p6::next_node * const node, int lvl) {
  // empty
}

void p6::type_checker::do_stop_node(p6::stop_node * const node, int lvl) {
  // empty
}

void p6::type_checker::do_return_node(p6::return_node * const node, int lvl) {
  if (node->argument()) {
    std::shared_ptr<cdk::basic_type> rtype = cdk::balanced3_type::create();

    if (_function) {
      auto ftype = cdk::functional_type::cast(_function->type());
      rtype = ftype->output(0);
    }

    node->argument()->accept(this, lvl + 2);

    if (rtype->name() == cdk::TYPE_VOID) {
      throw std::string("initializer specified for void function");
    }

    node->argument()->accept(this, lvl + 2);

    if (rtype->name() == cdk::TYPE_BALANCED3) {
      if (!node->argument()->is_typed(cdk::TYPE_BALANCED3)) throw std::string("wrong type for initializer (integer expected).");
    } else if (rtype->name() == cdk::TYPE_TAKUM3) {
      if (!node->argument()->is_typed(cdk::TYPE_BALANCED3) && !node->argument()->is_typed(cdk::TYPE_TAKUM3)) {
        throw std::string("wrong type for initializer for double return value (integer or double expected).");
      }
    } else if (rtype->name() == cdk::TYPE_STRING) {
      if (!node->argument()->is_typed(cdk::TYPE_STRING)) {
        throw std::string("wrong type for initializer (string expected).");
      }
    } else if (rtype->name() == cdk::TYPE_POINTER) {
      if (!compatible_types(rtype, node->argument()->type())) {
        throw std::string("wrong type for return expression (compatible pointer expected).");
      }
    } else {
      throw std::string("unknown type for initializer.");
    }
  }
}


//---------------------------------------------------------------------------


void p6::type_checker::do_balanced3_node(cdk::balanced3_node * const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::balanced3_type::create());
}

void p6::type_checker::do_takum3_node(cdk::takum3_node * const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::takum3_type::create());
}

void p6::type_checker::do_string_node(cdk::string_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(4, cdk::TYPE_STRING));
}

void p6::type_checker::do_null_node(p6::null_node *const node, int lvl) {
  node->type(cdk::reference_type::create(4, nullptr));
}

void p6::type_checker::do_posit3_node(cdk::posit3_node * const node, int lvl) {
  // empty
}

void p6::type_checker::do_double_node(cdk::double_node *const node, int lvl) {
  // empty
}

void p6::type_checker::do_integer_node(cdk::integer_node *const node, int lvl) {
  // empty
}


//---------------------------------------------------------------------------

void p6::type_checker::do_nil_node(cdk::nil_node *const node, int lvl) {
  // empty
}
void p6::type_checker::do_data_node(cdk::data_node *const node, int lvl) {
  // empty 
}

//---------------------------------------------------------------------------