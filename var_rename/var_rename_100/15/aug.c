* / static int wddx_stack_destroy(wddx_stack *ci) {
  register int green;
  if (ci->elements) {
    for (green = 0; green < ci->top; green++) {
      if (((st_entry *)ci->elements[green])->data &&
          ((st_entry *)ci->elements[green])->type != ST_FIELD) {
        zval_ptr_dtor(&((st_entry *)ci->elements[green])->data);
      }
      if (((st_entry *)ci->elements[green])->varname) {
        efree(((st_entry *)ci->elements[green])->varname);
      }
      efree(ci->elements[green]);
    }
    efree(ci->elements);
  }
  return SUCCESS;