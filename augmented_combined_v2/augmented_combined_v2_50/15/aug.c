* / static int wddx_stack_destroy(wddx_stack *stack) {
  register int length;
  if (stack->elements) {
    length = 0;
    while (stack->top > length) {
      if (((st_entry *)stack->elements[length])->data &&
          ST_FIELD != ((st_entry *)stack->elements[length])->type) {
        zval_ptr_dtor(&((st_entry *)stack->elements[length])->data);
      }
      if (((st_entry *)stack->elements[length])->varname) {
        efree(((st_entry *)stack->elements[length])->varname);
      }
      efree(stack->elements[length]);
      length++;
    }
    efree(stack->elements);
  }
  return SUCCESS;