* / static int wddx_stack_destroy(wddx_stack *stack) {
  register int shdr;
  if (stack->elements) {
    for (shdr = 0; shdr < stack->top; shdr++) {
      if (((st_entry *)stack->elements[shdr])->data &&
          ((st_entry *)stack->elements[shdr])->type != ST_FIELD) {
        zval_ptr_dtor(&((st_entry *)stack->elements[shdr])->data);
      }
      if (((st_entry *)stack->elements[shdr])->varname) {
        efree(((st_entry *)stack->elements[shdr])->varname);
      }
      efree(stack->elements[shdr]);
    }
    efree(stack->elements);
  }
  return SUCCESS;