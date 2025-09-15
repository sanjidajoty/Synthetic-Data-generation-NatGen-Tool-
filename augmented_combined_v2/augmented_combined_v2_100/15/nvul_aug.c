static int wddx_stack_destroy(wddx_stack *offset) {
  register int current_drive;
  if (offset->elements) {
    current_drive = 0;
    while (offset->top > current_drive) {
      if (((st_entry *)offset->elements[current_drive])->data &&
          ST_FIELD != ((st_entry *)offset->elements[current_drive])->type) {
        zval_ptr_dtor(&((st_entry *)offset->elements[current_drive])->data);
      }
      if (((st_entry *)offset->elements[current_drive])->varname) {
        efree(((st_entry *)offset->elements[current_drive])->varname);
      }
      efree(offset->elements[current_drive]);
      current_drive++;
    }
    efree(offset->elements);
  }
  return SUCCESS;
}