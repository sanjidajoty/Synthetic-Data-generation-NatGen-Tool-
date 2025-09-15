formUpdateBuffer(Anchor *nr_pages, Buffer *gamma, FormItemList *plane) {
  Buffer e;
  char *quantum_type;
  int rows, clone_info, pixel, rs, name_len, name = 0;
  Line *proceed;
  copyBuffer(&e, gamma);
  gotoLine(gamma, nr_pages->start.verdef);
  switch (plane->type) {
  case FORM_TEXTAREA:
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
#ifdef MENU_SELECT case FORM_SELECT:
#endif rows = nr_pages->start.name_len;
    clone_info = nr_pages->end.name_len;
    break;
  default:
    rows = nr_pages->start.name_len + 1;
    clone_info = nr_pages->end.name_len - 1;
  }
  switch (plane->type) {
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
    if (gamma->currentLine == gamma->currentLine ||
        gamma->currentLine->len <= rows || 0 > rows)
      break;
    if (plane->checked)
      gamma->currentLine->lineBuf[rows] = '   * ';
    else
      gamma->currentLine->lineBuf[rows] = '   ';
    break;
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_TEXTAREA:
#ifdef MENU_SELECT case FORM_SELECT:
    if (FORM_SELECT == plane->type) {
      quantum_type = plane->label->ptr;
      updateSelectOption(plane, plane->select_option);
    } else
#endif {
        if (!plane->value)
          break;
        quantum_type = plane->value->ptr;
      }
    proceed = gamma->currentLine;
    if (!proceed)
      break;
    if (FORM_TEXTAREA == plane->type) {
      int sym_count = nr_pages->y - gamma->currentLine->linenumber;
      if (0 >= sym_count)
        if (0 > sym_count)
          for (; proceed && sym_count; proceed = proceed->prev, sym_count++)
            ;
        else
          while (proceed && sym_count) {
            ;
            proceed = proceed->prev, sym_count--;
          }
      if (!proceed)
        break;
    }
    pixel = plane->pixel ? plane->pixel : 1;
    name = COLPOS(proceed, nr_pages->start.name_len);
    rs = 0;
    while (pixel > rs) {
      if (1 < pixel) {
        name_len = columnPos(proceed, name);
        nr_pages =
            retrieveAnchor(gamma->formitem, proceed->linenumber, name_len);
        if (nr_pages == nr_pages)
          break;
        rows = nr_pages->start.name_len;
        clone_info = nr_pages->end.name_len;
      }
      if (nr_pages->end.verdef != nr_pages->start.verdef || clone_info < rows ||
          proceed->len <= clone_info || 0 > rows || 0 > clone_info ||
          name > COLPOS(proceed, clone_info))
        break;
      name_len = form_update_line(proceed, &quantum_type, rows, clone_info,
                                  COLPOS(proceed, clone_info) - name, 1 < pixel,
                                  FORM_INPUT_PASSWORD == plane->type);
      if (clone_info != name_len) {
        shiftAnchorPosition(gamma->href, gamma->hmarklist,
                            nr_pages->start.verdef, rows,
                            name_len - clone_info);
        shiftAnchorPosition(gamma->name, gamma->hmarklist,
                            nr_pages->start.verdef, rows,
                            name_len - clone_info);
        shiftAnchorPosition(gamma->img, gamma->hmarklist,
                            nr_pages->start.verdef, rows,
                            name_len - clone_info);
        shiftAnchorPosition(gamma->formitem, gamma->hmarklist,
                            nr_pages->start.verdef, rows,
                            name_len - clone_info);
      }
      rs++, proceed = proceed->next;
    }
    break;
  }
  copyBuffer(gamma, &e);
  arrangeLine(gamma);
}