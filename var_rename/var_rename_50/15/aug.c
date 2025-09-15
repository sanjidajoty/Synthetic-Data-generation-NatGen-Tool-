* / static int wddx_stack_destroy(wddx_stack *stack) {
  register int dev;
  if (stack->elements) {
    for (dev = 0; dev < stack->top; dev++) {
      if (((st_entry *)stack->elements[dev])->data &&
          ((st_entry *)stack->elements[dev])->type != ST_FIELD) {
        zval_ptr_dtor(&((st_entry *)stack->elements[dev])->data);
      }
      if (((st_entry *)stack->elements[dev])->varname) {
        efree(((st_entry *)stack->elements[dev])->varname);
      }
      efree(stack->elements[dev]);
    }
    efree(stack->elements);
  }
  return SUCCESS;