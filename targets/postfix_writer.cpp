#include "targets/type_checker.h"
#include "targets/postfix_writer.h"
#include ".auto/all_nodes.h"  // all_nodes.h is automatically generated
#include "targets/frame_size_calculator.h"

//---------------------------------------------------------------------------

// UNARY


void p6::postfix_writer::do_unary_minus_node(cdk::unary_minus_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl); // determine the value

  if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.BNEG();
  } else {
    _pf.TNEG();
  }
}

void p6::postfix_writer::do_unary_plus_node(cdk::unary_plus_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl); // determine the value
}

//---------------------------------------------------------------------------

// ARITHMETIC


void p6::postfix_writer::do_add_node(cdk::add_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  std::shared_ptr < cdk::reference_type > btype;

  bool takum_left  = node->left()->is_typed(cdk::TYPE_TAKUM3);
  bool takum_right = node->right()->is_typed(cdk::TYPE_TAKUM3);
  bool pointer_left  = node->left()->is_typed(cdk::TYPE_POINTER);
  bool pointer_right = node->right()->is_typed(cdk::TYPE_POINTER);

  node->left()->accept(this, lvl);
  if (pointer_left) {
    node->right()->accept(this, lvl);
    _pf.B2I();

    // Get size of the referenced type
    btype = cdk::reference_type::cast(node->left()->type());
    _pf.INT(btype->referenced()->size());
    _pf.MUL();

    _pf.ADD();
  } else if (pointer_right) {
    _pf.B2I();

    // Get size of the referenced type
    btype = cdk::reference_type::cast(node->right()->type());
    _pf.INT(btype->referenced()->size());
    _pf.MUL();

    node->right()->accept(this, lvl);
    _pf.ADD();
  } else {
    if (!takum_left && takum_right) _pf.B2T();

    node->right()->accept(this, lvl);
    if (!takum_right && takum_left) _pf.B2T();
    if (takum_left || takum_right) _pf.TADD();
    else _pf.BADD();
  }
}

void p6::postfix_writer::do_sub_node(cdk::sub_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  std::shared_ptr < cdk::reference_type > type;

  bool takum_left  = node->left()->is_typed(cdk::TYPE_TAKUM3);
  bool takum_right = node->right()->is_typed(cdk::TYPE_TAKUM3);
  bool pointer_left  = node->left()->is_typed(cdk::TYPE_POINTER);
  bool pointer_right = node->right()->is_typed(cdk::TYPE_POINTER);

  node->left()->accept(this, lvl);

  if (pointer_left && pointer_right) {
    type = cdk::reference_type::cast(node->left()->type());
    int lbl = ++_lbl;
    node->right()->accept(this, lvl);
    _pf.SUB();

    _pf.DUP32();
    _pf.INT(0);
    _pf.JGE(mklbl(lbl)); // label
    _pf.NEG();

    _pf.LABEL(mklbl(lbl));
    _pf.INT(type->referenced()->size());


    _pf.DIV();
    _pf.I2B();


  } else if (pointer_left) {
    node->right()->accept(this, lvl);
    _pf.B2I();

    // Get size of the referenced type
    type = cdk::reference_type::cast(node->left()->type());
    _pf.INT(type->referenced()->size());
    _pf.MUL();

    _pf.ADD();
  } else if (pointer_right) {
    _pf.B2I();

    // Get size of the referenced type
    type = cdk::reference_type::cast(node->right()->type());
    _pf.INT(type->referenced()->size());
    _pf.MUL();

    node->right()->accept(this, lvl);
    _pf.ADD();
  } else {
    if (!takum_left && takum_right) _pf.B2T();

    node->right()->accept(this, lvl);
    if (!takum_right && takum_left) _pf.B2T();
    // TODO: POINTER subtraction arithmetic
    if (takum_left || takum_right) _pf.TSUB();
    else _pf.BSUB();
  }
}

void p6::postfix_writer::do_mul_node(cdk::mul_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  bool takum_left = node->left()->is_typed(cdk::TYPE_TAKUM3);
  bool takum_right = node->right()->is_typed(cdk::TYPE_TAKUM3);

  node->left()->accept(this, lvl);
  if (!takum_left && takum_right) _pf.B2T();
  
  node->right()->accept(this, lvl);
  if (!takum_right && takum_left) _pf.B2T();

  if (takum_left || takum_right) _pf.TMUL();
  else _pf.BMUL();
}

void p6::postfix_writer::do_div_node(cdk::div_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  bool takum_left = node->left()->is_typed(cdk::TYPE_TAKUM3);
  bool takum_right = node->right()->is_typed(cdk::TYPE_TAKUM3);

  node->left()->accept(this, lvl);
  if (!takum_left && takum_right) _pf.B2T();
  
  node->right()->accept(this, lvl);
  if (!takum_right && takum_left) _pf.B2T();
  
  if (takum_left || takum_right) _pf.TDIV();
  else _pf.BDIV();
}

void p6::postfix_writer::do_mod_node(cdk::mod_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->left()->accept(this, lvl);
  node->right()->accept(this, lvl);
  _pf.BMOD();
}


//---------------------------------------------------------------------------


// COMPARISONS


/*
true  -> balanced3 Op
false -> takum3 Op 
*/
bool p6::postfix_writer::checkOp(cdk::binary_operation_node *node, int lvl) {
  bool takum_left  = node->left()->is_typed(cdk::TYPE_TAKUM3);
  bool takum_right = node->right()->is_typed(cdk::TYPE_TAKUM3);

  node->right()->accept(this, lvl);
  if (!takum_right && takum_left) _pf.B2T();
  
  node->left()->accept(this, lvl);
  if (takum_right && !takum_left) _pf.B2T();

  return !(takum_left || takum_right);
}

void p6::postfix_writer::do_lt_node(cdk::lt_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (checkOp(node, lvl)) { 
    _pf.CALL("balanced3_lt");
    _functions_to_declare.insert("balanced3_lt");
    _pf.TRASH(16);
  } else {
    _pf.CALL("takum3_lt");
    _functions_to_declare.insert("takum3_lt");
    _pf.TRASH(32);
  }
  _pf.LDFVAL64I();
}

void p6::postfix_writer::do_le_node(cdk::le_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (checkOp(node, lvl)) {
    _pf.CALL("balanced3_le");
    _functions_to_declare.insert("balanced3_le");
    _pf.TRASH(16);
  } else {
    _pf.CALL("takum3_le");
    _functions_to_declare.insert("takum3_le");
    _pf.TRASH(32);
  }
  _pf.LDFVAL64I();
}

void p6::postfix_writer::do_ge_node(cdk::ge_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (checkOp(node, lvl)) {
    _pf.CALL("balanced3_ge");
    _functions_to_declare.insert("balanced3_ge");
    _pf.TRASH(16);    
  } else {
    _pf.CALL("takum3_ge");
    _functions_to_declare.insert("takum3_ge");
    _pf.TRASH(32);
  }
  _pf.LDFVAL64I();
}

void p6::postfix_writer::do_gt_node(cdk::gt_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (checkOp(node, lvl)) {
    _pf.CALL("balanced3_gt");
    _functions_to_declare.insert("balanced3_gt");
    _pf.TRASH(16);
  } else {
    _pf.CALL("takum3_gt");
    _functions_to_declare.insert("takum3_gt");
    _pf.TRASH(32);
  }
  _pf.LDFVAL64I();
}

void p6::postfix_writer::do_ne_node(cdk::ne_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (checkOp(node, lvl)) {
    _pf.CALL("balanced3_ne");
    _functions_to_declare.insert("balanced3_ne");
    _pf.TRASH(16);
  } else { 
    _pf.CALL("takum3_ne");
    _functions_to_declare.insert("takum3_ne");
    _pf.TRASH(32);
  }
  _pf.LDFVAL64I();
}

void p6::postfix_writer::do_eq_node(cdk::eq_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (checkOp(node, lvl)) {
    _pf.CALL("balanced3_eq");
    _functions_to_declare.insert("balanced3_eq");
    _pf.TRASH(16);
  } else {
    _pf.CALL("takum3_eq");
    _functions_to_declare.insert("takum3_eq");
    _pf.TRASH(32);
  }
  _pf.LDFVAL64I();
}


// LOGICAL


void p6::postfix_writer::do_not_node(cdk::not_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl + 2);
  _pf.KNOT();
}

void p6::postfix_writer::do_and_node(cdk::and_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  int lbl = ++_lbl;
  node->left()->accept(this, lvl + 2);
  _pf.DUP64();
  _pf.B2I();
  _pf.INT(0);
  _pf.JLT(mklbl(lbl));
  node->right()->accept(this, lvl + 2);
  _pf.KAND();
  _pf.ALIGN();
  _pf.LABEL(mklbl(lbl));
}

void p6::postfix_writer::do_or_node(cdk::or_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  int lbl = ++_lbl;
  node->left()->accept(this, lvl + 2);
  _pf.DUP64();
  _pf.B2I();
  _pf.INT(0);
  _pf.JGT(mklbl(lbl));
  node->right()->accept(this, lvl + 2);
  _pf.KOR();
  _pf.ALIGN();
  _pf.LABEL(mklbl(lbl));
}


//---------------------------------------------------------------------------


void p6::postfix_writer::do_program_node(p6::program_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  // generate the main function (RTS mandates that its name be "_main")
  _pf.TEXT();
  _pf.ALIGN();
  _pf.GLOBAL("_main", _pf.FUNC());
  _pf.LABEL("_main");
  frame_size_calculator lsc(_compiler, _symtab, _function);
  node->accept(&lsc, lvl);
  _pf.ENTER(lsc.localsize()); // total stack size reserved for local variables

  _retLabel = mklbl(++_lbl);

  _inFunctionBody = true;
  node->statements()->accept(this, lvl);
  _inFunctionBody = false;
  // end the main function
  _pf.LABEL(_retLabel);
  if(!_mainReturned) {
    _pf.INT(0);
    _pf.STFVAL32I();
  }
  _pf.LEAVE();
  _pf.RET();

  // these are just a few library function imports
  _pf.EXTERN("readi");
  for (std::string s : _functions_to_declare)
      _pf.EXTERN(s);
}

void p6::postfix_writer::do_block_node(p6::block_node * const node, int lvl) {
  _symtab.push();  // enter new scope

  if (node->declarations())
    node->declarations()->accept(this, lvl);

  if (node->instructions())
    node->instructions()->accept(this, lvl);

  _symtab.pop();   // leave scope
}

void p6::postfix_writer::do_sequence_node(cdk::sequence_node * const node, int lvl) {
  for (size_t i = 0; i < node->size(); i++) {
    node->node(i)->accept(this, lvl);
  }
}

void p6::postfix_writer::do_evaluation_node(p6::evaluation_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->argument()->accept(this, lvl); // determine the value

  if (node->argument()->is_typed(cdk::TYPE_INT)) {
    _pf.TRASH(4); // delete the evaluated value
  } else if (node->argument()->is_typed(cdk::TYPE_POINTER)) {
    _pf.TRASH(4); // delete the evaluated value
  } else if (node->argument()->is_typed(cdk::TYPE_STRING)) {
    _pf.TRASH(4); // delete the evaluated value's address
  } else if (node->argument()->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.TRASH(16);
  } else if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.TRASH(8);
  } else if (node->argument()->is_typed(cdk::TYPE_FUNCTIONAL)) {

  } else if (node->argument()->is_typed(cdk::TYPE_VOID)) {

  } else {
    std::cerr << "ERROR: CANNOT HAPPEN! (evaluation)" << std::endl;
    exit(1);
  }
}


//---------------------------------------------------------------------------


void p6::postfix_writer::do_addressOf_node(p6::addressOf_node * const node, int lvl) {
  node->lvalue()->accept(this, lvl + 2);
}


void p6::postfix_writer::do_index_node(p6::index_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (node->base()) {
    node->base()->accept(this, lvl);
  } else {
    // TODO
    // if (_function) {
    //   _pf.LOCV(-_function->type()->size());
    // } else {
    //   std::cerr << "FATAL: " << node->lineno() << ": trying to use return value outside function" << std::endl;
    // }
  }
  node->index()->accept(this, lvl);
  _pf.B2I();

  _pf.INT(node->type()->size());
  _pf.MUL();


  _pf.ADD(); // add pointer and index

}


void p6::postfix_writer::do_alloc_node(p6::alloc_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  node->argument()->accept(this, lvl);
  _pf.B2I();

  _pf.INT(node->type()->size());
  _pf.SHTL();

  _pf.ALLOC();
  _pf.SP();
}


void p6::postfix_writer::do_sizeof_node(p6::sizeof_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if(node->argument()->is_typed(cdk::TYPE_FUNCTIONAL)){
    auto ftype = cdk::functional_type::cast(node->argument()->type());
    _pf.INT(ftype->output(0)->size());
  } else {
    _pf.INT(node->argument()->type()->size());
  }
  _pf.I2B();
}


//---------------------------------------------------------------------------

// VARIABLE / FUNCTION


void p6::postfix_writer::do_func_definition_node(p6::func_definition_node * const node, int lvl) {
  if (_inFunctionBody || _inFunctionArgs) {
    std::cerr <<  "Cannot define function in body or in arguments"  << std::endl;
    exit(1);
  }
  ASSERT_SAFE_EXPRESSIONS;
  
  auto old_function = _function;
  _function =  new_symbol();
  _functions_to_declare.erase(_function->name());
  
  _retLabel = mklbl(++_lbl);
  
  _offset = 8; // IP, FP
  _symtab.push();

  if (node->params()->size() > 0) {
    _inFunctionArgs = true;
    for (size_t ix = 0; ix < node->params()->size(); ix++) {
      cdk::basic_node *arg = node->params()->node(ix);
      if (arg == nullptr) break; // this means an empty sequence of arguments
      arg->accept(this, 0); // the function symbol is at the top of the stack
    }
    _inFunctionArgs = false;
  }

  _pf.TEXT();
  _pf.ALIGN();
  if (node->is_public()) _pf.GLOBAL(_function->name(), _pf.FUNC());
  _pf.LABEL(_function->name());
  
  frame_size_calculator lsc(_compiler, _symtab, _function);
  node->accept(&lsc, lvl);
  _pf.ENTER(lsc.localsize());
  _offset = 0;

  bool was_in_function = _inFunctionBody; 
  _inFunctionBody = true;
  node->block()->accept(this, lvl + 4); 
  _inFunctionBody = was_in_function;

  _pf.LABEL(_retLabel);
  _pf.LEAVE();
  _pf.RET();

  _symtab.pop();
  
  _function = old_function; // previous function
}

void p6::postfix_writer::do_func_call_node(p6::func_call_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  auto symbol = _symtab.find(node->id());
  size_t argsSize = 0, n_args = node->args()->size();
  if (n_args > 0) {
    for (int argX = n_args - 1; argX >= 0; argX--) {
      cdk::expression_node *arg = dynamic_cast<cdk::expression_node*>(node->args()->node(argX));
      arg->accept(this, lvl + 2);

      if (symbol->argument_type(argX)->name() == cdk::TYPE_TAKUM3 && arg->is_typed(cdk::TYPE_BALANCED3)) {
        _pf.B2T();
      } else if (symbol->argument_type(argX)->name() == cdk::TYPE_BALANCED3 && arg->is_typed(cdk::TYPE_TAKUM3)) {
        _pf.T2B();
      }

      // If extern
      if(symbol->qualifier() == 3) {
        if(symbol->argument_type(argX)->name() == cdk::TYPE_BALANCED3) {
          argsSize += 4;
          _pf.B2I();
        } else if (symbol->argument_type(argX)->name() == cdk::TYPE_TAKUM3) {
          argsSize += 8;
          _pf.T2D();
        }
      } else {
        argsSize += symbol->argument_type(argX)->size();
      }
    }
  }

  _pf.CALL(node->id());
  if (argsSize != 0) _pf.TRASH(argsSize);
  
  auto ftype = cdk::functional_type::cast(symbol->type());
  auto rtype = ftype->output(0);

  if(symbol->qualifier() == 3) {
    if (rtype->name() == cdk::TYPE_BALANCED3) {
      _pf.LDFVAL32I();
      _pf.I2B();
    } else if (rtype->name() == cdk::TYPE_TAKUM3) {
      _pf.LDFVAL64F();
      _pf.D2T();
    } else if (rtype->name() == cdk::TYPE_VOID) {
      // no return val
    } else {
      _pf.LDFVAL32I();
    }
  } else {
    if(rtype->name() == cdk::TYPE_BALANCED3) {
      _pf.LDFVAL64I();
    } else if (rtype->name() == cdk::TYPE_TAKUM3) {
      _pf.LDFVAL32I();
      _pf.LDTAKUM3();
    } else if (rtype->name() == cdk::TYPE_VOID) {
      // no return val
    } else {
      _pf.LDFVAL32I();
    }
  }

}


void p6::postfix_writer::do_var_declaration_node(p6::var_declaration_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  if (node->qualifier() == 3) {   // extern
    _pf.EXTERN(node->name());
    return;
  }

  int offset = 0, sizeOf_type = node->type()->size();
  if (_inFunctionBody) {
    _offset -= sizeOf_type;
    offset = _offset;
  } else if (_inFunctionArgs) {
    offset = _offset;
    _offset += sizeOf_type;
  } else {
    // GLOBAL var
    offset = 0;
  } 

  auto symbol = new_symbol();
  if (symbol) {
    symbol->setOffset(offset);
    reset_new_symbol();
  }

  if (node->qualifier() == 2) {   // forward
    _functions_to_declare.insert(symbol->name());
    return;
  }
  
  if (_inFunctionBody) {
    if (node->value()) {
      node->value()->accept(this, lvl);
      if (node->type()->name() == cdk::TYPE_BALANCED3) {
        _pf.LOCAL(symbol->offset());
        _pf.STBALANCED3();
      } else if (node->type()->name() == cdk::TYPE_TAKUM3) {
        if (node->value()->is_typed(cdk::TYPE_BALANCED3))
          _pf.B2T();
        _pf.LOCAL(symbol->offset());
        _pf.STTAKUM3();

      } else if (node->type()->name() == cdk::TYPE_POINTER || node->type()->name() == cdk::TYPE_STRING) {
        _pf.LOCAL(symbol->offset());
        _pf.STINT();
      // auto case handled in type_checker
      }
    }
    // else Local non-initialized
  } else if (_inFunctionArgs) {

  } else { // GLOBAL
    auto id = node->name();
    if (node->value() == nullptr) {
      _pf.BSS();
      _pf.ALIGN();
      if (node->qualifier() == 1) _pf.GLOBAL(id, _pf.OBJ());
      _pf.LABEL(id);
      _pf.SALLOC(sizeOf_type);

    } else {
      if (node->type()->name() == cdk::TYPE_BALANCED3 
        || node->type()->name() == cdk::TYPE_TAKUM3 
        || node->type()->name() == cdk::TYPE_POINTER) {
        _pf.DATA();
        _pf.ALIGN();
        if (node->qualifier() == 1) {// public
          if (node->type()->name() == cdk::TYPE_FUNCTIONAL) {
            _pf.GLOBAL(node->name(), _pf.FUNC());
          } else {
            _pf.GLOBAL(node->name(), _pf.OBJ());
          }
        }
        _pf.LABEL(id);
        
        node->value()->accept(this, lvl);

      } else if (node->type()->name() == cdk::TYPE_STRING) {
        int lbl;
        _pf.RODATA();
        _pf.ALIGN();
        _pf.LABEL(mklbl(lbl = ++_lbl));
        _pf.SSTRING(dynamic_cast<cdk::string_node*>(node->value())->value());

        _pf.DATA();
        _pf.ALIGN();
        if (node->qualifier() == 1) _pf.GLOBAL(id, _pf.OBJ());
        _pf.LABEL(id);
        _pf.SADDR(mklbl(lbl));
      }
    }
  }
}

void p6::postfix_writer::do_variable_node(cdk::variable_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;

  const std::string &id = node->name();
  auto symbol = _symtab.find(id);
  if (symbol->global()) _pf.ADDR(symbol->name());
  else _pf.LOCAL(symbol->offset());
}


void p6::postfix_writer::do_assignment_node(cdk::assignment_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->rvalue()->accept(this, lvl); // determine the new value
  if (node->rvalue()->type()->name() == cdk::TYPE_BALANCED3) {
    _pf.DUP64();
  } else if (node->rvalue()->type()->name() == cdk::TYPE_TAKUM3) {
    _pf.DUP128();
  } else {
    _pf.DUP32();
  }
  node->lvalue()->accept(this, lvl); // where to store the value
  if(node->lvalue()->type()->name() == cdk::TYPE_BALANCED3){
    _pf.STBALANCED3(); // store the value at address
  } else if(node->lvalue()->type()->name() == cdk::TYPE_TAKUM3){
    _pf.STTAKUM3(); // store the value at address
  } else {
    _pf.STINT();
  }
}


void p6::postfix_writer::do_rvalue_node(cdk::rvalue_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  node->lvalue()->accept(this, lvl);
  if (node->type()->name() == cdk::TYPE_BALANCED3) {
    _pf.LDBALANCED3();
  } else if (node->type()->name() == cdk::TYPE_TAKUM3) {
    _pf.LDTAKUM3();
  } else {
    _pf.LDINT(); // pointers ...
  }
}


//---------------------------------------------------------------------------

// INPUT/OUTPUT


void p6::postfix_writer::do_print_node(p6::print_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  for (size_t ix = 0; ix < node->arguments()->size(); ++ix) {
    auto child = dynamic_cast<cdk::expression_node*>(node->arguments()->node(ix));

    child->accept(this, lvl); // expression to print

    if (child->is_typed(cdk::TYPE_BALANCED3)) {
      _pf.CALL("balanced3_print");
      _functions_to_declare.insert("balanced3_print");
      _pf.TRASH(8);
    } else if (child->is_typed(cdk::TYPE_STRING)) {
      _pf.CALL("prints");
      _functions_to_declare.insert("prints");
      _pf.TRASH(4);
    } else if (child->is_typed(cdk::TYPE_TAKUM3)) {
      _pf.CALL("takum3_print");
      _functions_to_declare.insert("takum3_print");
      _pf.TRASH(16);
    } else {
      std::cerr << "ERROR: CANNOT HAPPEN! (print)" << std::endl;
      exit(1);
    }
  }
  if (node->newline()) {
    _pf.CALL("println");
    _functions_to_declare.insert("println");
  }
}

void p6::postfix_writer::do_input_node(p6::input_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (node->is_typed(cdk::TYPE_BALANCED3)) {
    _pf.CALL("balanced3_read");
    _functions_to_declare.insert("balanced3_read");
    _pf.LDFVAL64I();
  } else if (node->is_typed(cdk::TYPE_TAKUM3)) {
    _pf.SP();
    _pf.CALL("takum3_read");
    _functions_to_declare.insert("takum3_read");
    _pf.LDFVAL32I();
    _pf.LDTAKUM3();
  } else {
    std::cerr << "FATAL: " << node->lineno() << ": cannot read type" << std::endl;
    return;
  }
}


//---------------------------------------------------------------------------

// CONTROL FLOW


void p6::postfix_writer::do_while_node(p6::while_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  _forBeg.push(++_lbl);
  _forEnd.push(++_lbl);
  _pf.LABEL(mklbl(_forBeg.top()));
  node->condition()->accept(this, lvl);
  _pf.B2I();
  _pf.INT(0);
  _pf.JLE(mklbl(_forEnd.top()));
  node->block()->accept(this, lvl + 2);
  _pf.JMP(mklbl(_forBeg.top()));
  _pf.LABEL(mklbl(_forEnd.top()));

  _forBeg.pop();
  _forEnd.pop();
}

void p6::postfix_writer::do_next_node(p6::next_node * const node, int lvl) {
  //ASSERT_SAFE_EXPRESSIONS;
  int n = node->level();
  if (_forBeg.size() > 0 && _forBeg.size() < (size_t)n) {
    std::cerr << "ERROR: CANNOT HAPPEN! -> Invalid Next" << std::endl;
    exit(1);
  }
  auto tmp = _forBeg;
  for (int i = 1; i < n; i++) tmp.pop();
  _pf.JMP(mklbl(tmp.top()));
}

void p6::postfix_writer::do_stop_node(p6::stop_node * const node, int lvl) {
  // ASSERT_SAFE_EXPRESSION;
  int n = node->level();
  if (_forEnd.size() > 0 && _forEnd.size() < (size_t)n) {
    std::cerr << "ERROR: CANNOT HAPPEN! -> Invalid Stop" << std::endl;
    exit(1);
  }
  auto tmp = _forEnd;
  for (int i = 1; i < n; i++)  tmp.pop();
  _pf.JMP(mklbl(tmp.top()));
}


void p6::postfix_writer::do_if_node(p6::if_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  int lbl1;
  node->condition()->accept(this, lvl);
  _pf.B2I();
  _pf.INT(0);
  _pf.JLE(mklbl(lbl1 = ++_lbl));
  node->block()->accept(this, lvl + 2);
  _pf.LABEL(mklbl(lbl1));
}

void p6::postfix_writer::do_if_else_node(p6::if_else_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  int lbl1, lbl2;
  node->condition()->accept(this, lvl);
  _pf.B2I();
  _pf.INT(0);
  _pf.JLE(mklbl(lbl1 = ++_lbl));
  node->thenblock()->accept(this, lvl + 2);
  _pf.JMP(mklbl(lbl2 = ++_lbl));
  _pf.LABEL(mklbl(lbl1));
  node->elseblock()->accept(this, lvl + 2);
  _pf.LABEL(mklbl(lbl1 = lbl2));
}


void p6::postfix_writer::do_return_node(p6::return_node * const node, int lvl) {
  if (_function != nullptr) {
    auto ftype = cdk::functional_type::cast(_function->type());
    auto rtype = ftype->output(0);

    if (rtype->name() != cdk::TYPE_VOID) {
      node->argument()->accept(this, lvl + 2);
      
      if (rtype->name() == cdk::TYPE_BALANCED3) {
        _pf.STFVAL64I();
        
      } else if (rtype->name() == cdk::TYPE_TAKUM3) {
        if (node->argument()->type()->name() == cdk::TYPE_BALANCED3) _pf.B2T();
        _pf.SP();
        _pf.STFVAL32I(); // takum3 return pointer logic
        
      } else if (rtype->name() == cdk::TYPE_STRING || rtype->name() == cdk::TYPE_POINTER) {
        _pf.STFVAL32I();
      } else if (rtype->name() == cdk::TYPE_FUNCTIONAL) {
        // TODO
      }
    }
  } else {
    _mainReturned = true;
    // _function is null -> main body (begin-end)
    if (node->argument()) {
      node->argument()->accept(this, lvl + 2);
      if (node->argument()->is_typed(cdk::TYPE_BALANCED3)) _pf.B2I();
      _pf.STFVAL64I();
    }
  }

  _pf.JMP(_retLabel);
}


//---------------------------------------------------------------------------

// TYPES


void p6::postfix_writer::do_balanced3_node(cdk::balanced3_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (_inFunctionBody) {
    _pf.BALANCED3(node->value());
  } else {
    _pf.SBALANCED3(node->value());
  }
}

void p6::postfix_writer::do_takum3_node(cdk::takum3_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  std::cout << "DEBUG: Double node value is " << node->value().to_string() << std::endl;
  if (_inFunctionBody) {
    _pf.TAKUM3(node->value());
  } else {
    _pf.STAKUM3(node->value());
  }
}

void p6::postfix_writer::do_string_node(cdk::string_node * const node, int lvl) {
  int lbl1;

  /* generate the string */
  _pf.RODATA(); // strings are DATA readonly
  _pf.ALIGN(); // make sure we are aligned
  _pf.LABEL(mklbl(lbl1 = ++_lbl)); // give the string a name
  _pf.SSTRING(node->value()); // output string characters

  /* leave the address on the stack */
  _pf.TEXT(); // return to the TEXT segment
  _pf.ADDR(mklbl(lbl1)); // the string to be printed
}

void p6::postfix_writer::do_null_node(p6::null_node * const node, int lvl) {
  ASSERT_SAFE_EXPRESSIONS;
  if (_inFunctionBody) {
    _pf.INT(0);
  } else {
    _pf.SINT(0);
  }
}

void p6::postfix_writer::do_posit3_node(cdk::posit3_node * const node, int lvl) {
  // empty
}

void p6::postfix_writer::do_double_node(cdk::double_node * const node, int lvl) {
  // empty
}

void p6::postfix_writer::do_integer_node(cdk::integer_node * const node, int lvl) {
  // empty
}

//---------------------------------------------------------------------------

void p6::postfix_writer::do_nil_node(cdk::nil_node * const node, int lvl) {
  // TODO
}

void p6::postfix_writer::do_data_node(cdk::data_node * const node, int lvl) {
  // TODO
}

//---------------------------------------------------------------------------
