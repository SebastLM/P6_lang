#include <string>
#include "targets/type_checker.h"
#include ".auto/all_nodes.h"  // automatically generated
#include <cdk/types/primitive_type.h>
#define ASSERT_UNSPEC { if (node->type() != nullptr && !node->is_typed(cdk::TYPE_UNSPEC)) return; }

//---------------------------------------------------------------------------

// HELPER


bool int_op(cdk::binary_operation_node *const node) {

  bool l_type_int = node->left()->is_typed(cdk::TYPE_BALANCED3);

  bool r_type_int = node->right()->is_typed(cdk::TYPE_BALANCED3);

  return (l_type_int && r_type_int);
}

bool real_op(cdk::binary_operation_node *const node) {
  bool l_type_real = node->left()->is_typed(cdk::TYPE_TAKUM3);

  bool r_type_real = node->right()->is_typed(cdk::TYPE_TAKUM3);

  bool pointer = node->left()->is_typed(cdk::TYPE_POINTER);

  return (!pointer && (l_type_real || r_type_real));
}

bool pointer_op(cdk::binary_operation_node *const node) {
  bool l_type_int = node->left()->is_typed(cdk::TYPE_BALANCED3);

  bool l_type_pointer = node->left()->is_typed(cdk::TYPE_POINTER);
    
  bool r_type_int = node->right()->is_typed(cdk::TYPE_BALANCED3);

  bool r_type_pointer = node->right()->is_typed(cdk::TYPE_POINTER);

  return ((l_type_int && r_type_pointer) || (l_type_pointer && r_type_int));
}


//---------------------------------------------------------------------------

// UNARY


void p6::type_checker::processUnaryExpression(cdk::unary_operation_node *const node, int lvl) {
  node->argument()->accept(this, lvl + 2);

  if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));

  } else if(node->argument()->is_typed(cdk::TYPE_TAKUM3)){
    node->type(cdk::primitive_type::create(16, cdk::TYPE_TAKUM3));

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
      && !(node->left()->is_typed(cdk::TYPE_POINTER)))  {
        throw std::string("wrong type in left argument of binary expression");
  }
  if (!(node->right()->is_typed(cdk::TYPE_BALANCED3))
      && !(node->right()->is_typed(cdk::TYPE_TAKUM3))
      && !node->right()->is_typed(cdk::TYPE_POINTER))  {
        throw std::string("wrong type in right argument of binary expression");
  }
}

void p6::type_checker::processBinaryAdditiveExpression(cdk::binary_operation_node *const node, int lvl, bool subtraction) {
  ASSERT_UNSPEC;
  processBinaryExpression(node, lvl);

  if (real_op(node)) {
    // real real | int real
    node->type(cdk::primitive_type::create(16, cdk::TYPE_TAKUM3));

  } else if (pointer_op(node)) {
    // int point
    node->type(cdk::primitive_type::create(4, cdk::TYPE_POINTER));

  } else if (subtraction && (node->left()->is_typed(cdk::TYPE_POINTER) && node->right()->is_typed(cdk::TYPE_POINTER))) {
    // point point
    node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));

  } else if (int_op(node)) {
    // int int
    node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));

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
    node->type(cdk::primitive_type::create(8, cdk::TYPE_TAKUM3));
  } else if (int_op(node)) {
    node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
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
    node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));  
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
    node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
  } else if (node->argument()->is_typed(cdk::TYPE_UNSPEC)) {
    node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
    node->argument()->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
  } else {
    throw std::string("wrong type in unary logical expression");
  }
}

void p6::type_checker::do_and_node(cdk::and_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);
  
  if (int_op(node))
    node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
  else throw std::string("wrong type in 'and' logical expression");
}

void p6::type_checker::do_or_node(cdk::or_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->left()->accept(this, lvl + 2);
  node->right()->accept(this, lvl + 2);

  if (int_op(node))
    node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
  else throw std::string("wrong type in 'and' logical expression");
}


//---------------------------------------------------------------------------


void p6::type_checker::do_program_node(p6::program_node *const node, int lvl) {
  // EMPTY
}

void p6::type_checker::do_block_node(p6::block_node * const node, int lvl) {
  // TODO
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
  // TODO
}

void p6::type_checker::do_index_node(p6::index_node * const node, int lvl) {
  ASSERT_UNSPEC;
  std::shared_ptr < cdk::reference_type > btype;

  if (node->base()) {
    node->base()->accept(this, lvl + 2);
    btype = cdk::reference_type::cast(node->base()->type());
    if (!node->base()->is_typed(cdk::TYPE_POINTER)) throw std::string("pointer expression expected in index left-value");
  }

  node->index()->accept(this, lvl + 2);
  if (!node->index()->is_typed(cdk::TYPE_INT)) throw std::string("integer expression expected in left-value index");

  node->type(btype->referenced());
}

void p6::type_checker::do_alloc_node(p6::alloc_node * const node, int lvl) {
  // TODO
}

void p6::type_checker::do_sizeof_node(p6::sizeof_node * const node, int lvl) {
  // TODO
}


//---------------------------------------------------------------------------

// VARIABLE / FUNCTION


void p6::type_checker::do_func_definition_node(p6::func_definition_node * const node, int lvl) {
  // TODO
}

void p6::type_checker::do_func_call_node(p6::func_call_node * const node, int lvl) {
  // TODO
}


void p6::type_checker::do_var_declaration_node(p6::var_declaration_node * const node, int lvl) {
  if (node->value() != nullptr) {
    node->value()->accept(this, lvl + 2);

    if (node->is_typed(cdk::TYPE_BALANCED3)) {
      if (!node->value()->is_typed(cdk::TYPE_BALANCED3)) {
        throw std::string("wrong type for initialized value (balanced3 expected).");
      }
    
    } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
      if (!node->value()->is_typed(cdk::TYPE_BALANCED3) && !node->value()->is_typed(cdk::TYPE_TAKUM3)) {
        throw std::string("wrong type for initialized value (integer or double expected).");
      }
    
    } else if (node->is_typed(cdk::TYPE_STRING)) {
      if (!node->value()->is_typed(cdk::TYPE_STRING)) {
        throw std::string("wrong type for initialized value (string expected).");
      }
    } else if (node->is_typed(cdk::TYPE_POINTER)) {
      
    
    
      if (!node->value()->is_typed(cdk::TYPE_POINTER)) {
        auto in = (cdk::literal_node<int>*)node->value();
        if (in == nullptr || in->value() != 0) throw std::string("wrong type for initialized value (pointer expected).");
      }
    
    } else {
      throw std::string("unknown type for initialized value.");
    }
  }

  const std::string &id = node->name();
  auto symbol = p6::make_symbol(node->qualifier(), node->type(), node->name(), (bool)node->value());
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

  try {
    node->lvalue()->accept(this, lvl);
  } catch (const std::string &id) {
    auto symbol = make_symbol(0, cdk::primitive_type::create(4, cdk::TYPE_BALANCED3), id, false);
    _symtab.insert(id, symbol);
    _parent->set_new_symbol(symbol);  // advise parent that a symbol has been inserted
    node->lvalue()->accept(this, lvl);
  }

  if (!node->lvalue()->is_typed(cdk::TYPE_INT))
    throw std::string("wrong type in left argument of assignment expression");

  node->rvalue()->accept(this, lvl + 2);
  if (!node->rvalue()->is_typed(cdk::TYPE_INT))
    throw std::string("wrong type in right argument of assignment expression");

  // in Simple, expressions are always int
  node->type(cdk::primitive_type::create(4, cdk::TYPE_INT));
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
  }
}

void p6::type_checker::do_input_node(p6::input_node *const node, int lvl) {
  // TODO
}


//---------------------------------------------------------------------------

// CONTROL FLOW


void p6::type_checker::do_while_node(p6::while_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
}

void p6::type_checker::do_if_node(p6::if_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
  if (!node->condition()->is_typed(cdk::TYPE_BALANCED3) && !node->condition()->is_typed(cdk::TYPE_TAKUM3)) {
    throw std::string(
      std::string("Expected numeric condition got: ") + node->condition()->type()->to_string()
    );
  }
}

void p6::type_checker::do_if_else_node(p6::if_else_node *const node, int lvl) {
  node->condition()->accept(this, lvl + 4);
  if (!node->condition()->is_typed(cdk::TYPE_BALANCED3) && !node->condition()->is_typed(cdk::TYPE_TAKUM3)) {
    throw std::string(
      std::string("Expected numeric condition got: ") + node->condition()->type()->to_string()
    );
  }
}


void p6::type_checker::do_next_node(p6::next_node * const node, int lvl) {
  // TODO
}

void p6::type_checker::do_stop_node(p6::stop_node * const node, int lvl) {
  // TODO
}

void p6::type_checker::do_return_node(p6::return_node * const node, int lvl) {
}


//---------------------------------------------------------------------------


void p6::type_checker::do_balanced3_node(cdk::balanced3_node * const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(8, cdk::TYPE_BALANCED3));
}

void p6::type_checker::do_takum3_node(cdk::takum3_node * const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(16, cdk::TYPE_TAKUM3));
}

void p6::type_checker::do_string_node(cdk::string_node *const node, int lvl) {
  ASSERT_UNSPEC;
  node->type(cdk::primitive_type::create(4, cdk::TYPE_STRING));
}

void p6::type_checker::do_null_node(p6::null_node *const node, int lvl) {
  ASSERT_UNSPEC;
  // TODO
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
  // TODO
}
void p6::type_checker::do_data_node(cdk::data_node *const node, int lvl) {
  // TODO
}

//---------------------------------------------------------------------------