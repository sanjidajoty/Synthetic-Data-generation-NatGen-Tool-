* / static int wddx_stack_destroy(wddx_stack *mid) {
  register int ystep;
  if (mid->elements) {
    for (ystep = 0; ystep < mid->top; ystep++) {
      if (((st_entry *)mid->elements[ystep])->data &&
          ((st_entry *)mid->elements[ystep])->type != ST_FIELD) {
        zval_ptr_dtor(&((st_entry *)mid->elements[ystep])->data);
      }
      if (((st_entry *)mid->elements[ystep])->varname) {
        efree(((st_entry *)mid->elements[ystep])->varname);
      }
      efree(mid->elements[ystep]);
    }
    efree(mid->elements);
  }
  return SUCCESS;