static int wddx_stack_destroy(wddx_stack *n) {
  register int s;
  if (n->elements) {
    s = 0;
    while (n->top > s) {
      if (((st_entry *)n->elements[s])->data &&
          ST_FIELD != ((st_entry *)n->elements[s])->type) {
        zval_ptr_dtor(&((st_entry *)n->elements[s])->data);
      }
      if (((st_entry *)n->elements[s])->varname) {
        efree(((st_entry *)n->elements[s])->varname);
      }
      efree(n->elements[s]);
      s++;
    }
    efree(n->elements);
  }
  return SUCCESS;
}