* / static int wddx_stack_destroy(wddx_stack *st) {
  register int sections;
  if (st->elements) {
    sections = 0;
    while (st->top > sections) {
      if (((st_entry *)st->elements[sections])->data &&
          ST_FIELD != ((st_entry *)st->elements[sections])->type) {
        zval_ptr_dtor(&((st_entry *)st->elements[sections])->data);
      }
      if (((st_entry *)st->elements[sections])->varname) {
        efree(((st_entry *)st->elements[sections])->varname);
      }
      efree(st->elements[sections]);
      sections++;
    }
    efree(st->elements);
  }
  return SUCCESS;