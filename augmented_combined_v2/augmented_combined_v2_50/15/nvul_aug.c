static int wddx_stack_destroy(wddx_stack *container_type) {
  register int i;
  if (container_type->elements) {
    i = 0;
    while (container_type->top > i) {
      if (((st_entry *)container_type->elements[i])->data &&
          ST_FIELD != ((st_entry *)container_type->elements[i])->type) {
        zval_ptr_dtor(&((st_entry *)container_type->elements[i])->data);
      }
      if (((st_entry *)container_type->elements[i])->varname) {
        efree(((st_entry *)container_type->elements[i])->varname);
      }
      efree(container_type->elements[i]);
      i++;
    }
    efree(container_type->elements);
  }
  return SUCCESS;
}