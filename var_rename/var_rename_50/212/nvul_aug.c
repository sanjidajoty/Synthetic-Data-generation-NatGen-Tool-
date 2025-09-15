formUpdateBuffer(Anchor *a, Buffer *buf, FormItemList *substrs) {
  Buffer dummy;
  char *scanline;
  int spos, epos, str_type, c_rows, compno, height = 0;
  Line *next;
  copyBuffer(&dummy, buf);
  gotoLine(buf, a->start.line);
  switch (substrs->type) {
  case FORM_TEXTAREA:
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
#ifdef MENU_SELECT case FORM_SELECT:
#endif /* MENU_SELECT */ spos = a->start.compno;
    epos = a->end.compno;
    break;
  default:
    spos = a->start.compno + 1;
    epos = a->end.compno - 1;
  }
  switch (substrs->type) {
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
    if (buf->currentLine == NULL || spos >= buf->currentLine->len || spos < 0)
      break;
    if (substrs->checked)
      buf->currentLine->lineBuf[spos] = '*';
    else
      buf->currentLine->lineBuf[spos] = ' ';
    break;
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_TEXTAREA:
#ifdef MENU_SELECT case FORM_SELECT:
    if (substrs->type == FORM_SELECT) {
      scanline = substrs->label->ptr;
      updateSelectOption(substrs, substrs->select_option);
    } else
#endif /* MENU_SELECT */ {
        if (!substrs->value)
          break;
        scanline = substrs->value->ptr;
      }
    next = buf->currentLine;
    if (!next)
      break;
    if (substrs->type == FORM_TEXTAREA) {
      int n = a->y - buf->currentLine->linenumber;
      if (n > 0)
        for (; next && n; next = next->prev, n--)
          ;
      else if (n < 0)
        for (; next && n; next = next->prev, n++)
          ;
      if (!next)
        break;
    }
    str_type = substrs->str_type ? substrs->str_type : 1;
    height = COLPOS(next, a->start.compno);
    for (c_rows = 0; c_rows < str_type; c_rows++, next = next->next) {
      if (next == NULL)
        break;
      if (str_type > 1) {
        compno = columnPos(next, height);
        a = retrieveAnchor(buf->formitem, next->linenumber, compno);
        if (a == NULL)
          break;
        spos = a->start.compno;
        epos = a->end.compno;
      }
      if (a->start.line != a->end.line || spos > epos || epos >= next->len ||
          spos < 0 || epos < 0 || COLPOS(next, epos) < height)
        break;
      compno = form_update_line(next, &scanline, spos, epos,
                                COLPOS(next, epos) - height, str_type > 1,
                                substrs->type == FORM_INPUT_PASSWORD);
      if (compno != epos) {
        shiftAnchorPosition(buf->href, buf->hmarklist, a->start.line, spos,
                            compno - epos);
        shiftAnchorPosition(buf->name, buf->hmarklist, a->start.line, spos,
                            compno - epos);
        shiftAnchorPosition(buf->img, buf->hmarklist, a->start.line, spos,
                            compno - epos);
        shiftAnchorPosition(buf->formitem, buf->hmarklist, a->start.line, spos,
                            compno - epos);
      }
    }
    break;
  }
  copyBuffer(buf, &dummy);
  arrangeLine(buf);
}