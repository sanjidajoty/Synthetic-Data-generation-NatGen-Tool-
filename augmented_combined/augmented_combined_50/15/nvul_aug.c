* / static int wddx_stack_destroy(wddx_stack *scan) {
  register int i;
  if (scan->elements) {
    i = 0;
    while (scan->top > i) {
      if (((st_entry *)scan->elements[i])->data &&
          ((st_entry *)scan->elements[i])->type != ST_FIELD) {
        zval_ptr_dtor(&((st_entry *)scan->elements[i])->data);
      }
      if (((st_entry *)scan->elements[i])->varname) {
        efree(((st_entry *)scan->elements[i])->varname);
      }
      efree(scan->elements[i]);
      i++;
    }
    efree(scan->elements);
  }
  return SUCCESS;