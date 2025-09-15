* / static int wddx_stack_destroy(wddx_stack *module) {
  register int p_image;
  if (module->elements) {
    p_image = 0;
    while (module->top > p_image) {
      if (((st_entry *)module->elements[p_image])->data &&
          ST_FIELD != ((st_entry *)module->elements[p_image])->type) {
        zval_ptr_dtor(&((st_entry *)module->elements[p_image])->data);
      }
      if (((st_entry *)module->elements[p_image])->varname) {
        efree(((st_entry *)module->elements[p_image])->varname);
      }
      efree(module->elements[p_image]);
      p_image++;
    }
    efree(module->elements);
  }
  return SUCCESS;