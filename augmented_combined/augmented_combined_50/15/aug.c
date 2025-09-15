* / static int wddx_stack_destroy(wddx_stack *stack) {
  register int separate;
  if (stack->elements) {
    separate = 0;
    while (stack->top > separate) {
      if (((st_entry *)stack->elements[separate])->data &&
          ((st_entry *)stack->elements[separate])->type != ST_FIELD) {
        zval_ptr_dtor(&((st_entry *)stack->elements[separate])->data);
      }
      if (((st_entry *)stack->elements[separate])->varname) {
        efree(((st_entry *)stack->elements[separate])->varname);
      }
      efree(stack->elements[separate]);
      separate++;
    }
    efree(stack->elements);
  }
  return SUCCESS;