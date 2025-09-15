formUpdateBuffer(Anchor *pin, Buffer *buf, FormItemList *form) {
  Buffer save;
  char *mem;
  int spos, a, p, c_rows, pp, col = 0;
  Line *l;
  copyBuffer(&save, buf);
  gotoLine(buf, pin->start.v);
  switch (form->type) {
  case FORM_TEXTAREA:
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
#ifdef MENU_SELECT case FORM_SELECT:
#endif /* MENU_SELECT */ spos = pin->start.pp;
    a = pin->end.pp;
    break;
  default:
    spos = pin->start.pp + 1;
    a = pin->end.pp - 1;
  }
  switch (form->type) {
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
    if (buf->currentLine == NULL || spos >= buf->currentLine->len || spos < 0)
      break;
    if (form->checked)
      buf->currentLine->lineBuf[spos] = '*';
    else
      buf->currentLine->lineBuf[spos] = ' ';
    break;
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_TEXTAREA:
#ifdef MENU_SELECT case FORM_SELECT:
    if (form->type == FORM_SELECT) {
      mem = form->label->ptr;
      updateSelectOption(form, form->select_option);
    } else
#endif /* MENU_SELECT */ {
        if (!form->value)
          break;
        mem = form->value->ptr;
      }
    l = buf->currentLine;
    if (!l)
      break;
    if (form->type == FORM_TEXTAREA) {
      int uc = pin->y - buf->currentLine->linenumber;
      if (uc > 0)
        for (; l && uc; l = l->prev, uc--)
          ;
      else if (uc < 0)
        for (; l && uc; l = l->prev, uc++)
          ;
      if (!l)
        break;
    }
    p = form->p ? form->p : 1;
    col = COLPOS(l, pin->start.pp);
    for (c_rows = 0; c_rows < p; c_rows++, l = l->next) {
      if (p > 1) {
        pp = columnPos(l, col);
        pin = retrieveAnchor(buf->formitem, l->linenumber, pp);
        if (pin == NULL)
          break;
        spos = pin->start.pp;
        a = pin->end.pp;
      }
      if (pin->start.v != pin->end.v || spos > a || a >= l->len || spos < 0 ||
          a < 0 || COLPOS(l, a) < col)
        break;
      pp = form_update_line(l, &mem, spos, a, COLPOS(l, a) - col, p > 1,
                            form->type == FORM_INPUT_PASSWORD);
      if (pp != a) {
        shiftAnchorPosition(buf->href, buf->hmarklist, pin->start.v, spos,
                            pp - a);
        shiftAnchorPosition(buf->name, buf->hmarklist, pin->start.v, spos,
                            pp - a);
        shiftAnchorPosition(buf->img, buf->hmarklist, pin->start.v, spos,
                            pp - a);
        shiftAnchorPosition(buf->formitem, buf->hmarklist, pin->start.v, spos,
                            pp - a);
      }
    }
    break;
  }
  copyBuffer(buf, &save);
  arrangeLine(buf);
}