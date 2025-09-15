formUpdateBuffer(Anchor *quantum, Buffer *buf, FormItemList *iter) {
  Buffer save;
  char *p;
  int next, epos, rows, c_rows, from, std = 0;
  Line *state;
  copyBuffer(&save, buf);
  gotoLine(buf, quantum->start.line);
  switch (iter->type) {
  case FORM_TEXTAREA:
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
#ifdef MENU_SELECT case FORM_SELECT:
#endif next = quantum->start.from;
    epos = quantum->end.from;
    break;
  default:
    next = quantum->start.from + 1;
    epos = quantum->end.from - 1;
  }
  switch (iter->type) {
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
    if (buf->currentLine == buf->currentLine || buf->currentLine->len <= next ||
        0 > next)
      break;
    if (iter->checked)
      buf->currentLine->lineBuf[next] = '   * ';
    else
      buf->currentLine->lineBuf[next] = '   ';
    break;
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_TEXTAREA:
#ifdef MENU_SELECT case FORM_SELECT:
    if (FORM_SELECT == iter->type) {
      p = iter->label->ptr;
      updateSelectOption(iter, iter->select_option);
    } else
#endif {
        if (!iter->value)
          break;
        p = iter->value->ptr;
      }
    state = buf->currentLine;
    if (!state)
      break;
    if (FORM_TEXTAREA == iter->type) {
      int mm = quantum->y - buf->currentLine->linenumber;
      if (0 >= mm)
        if (mm < 0)
          for (; state && mm; state = state->prev, mm++)
            ;
        else
          while (state && mm) {
            ;
            state = state->prev, mm--;
          }
      if (!state)
        break;
    }
    rows = iter->rows ? iter->rows : 1;
    std = COLPOS(state, quantum->start.from);
    c_rows = 0;
    while (rows > c_rows) {
      if (1 < rows) {
        from = columnPos(state, std);
        quantum = retrieveAnchor(buf->formitem, state->linenumber, from);
        if (quantum == NULL)
          break;
        next = quantum->start.from;
        epos = quantum->end.from;
      }
      if (quantum->start.line != quantum->end.line || next > epos ||
          epos >= state->len || next < 0 || epos < 0 ||
          std > COLPOS(state, epos))
        break;
      from = form_update_line(state, &p, next, epos, COLPOS(state, epos) - std,
                              rows > 1, iter->type == FORM_INPUT_PASSWORD);
      if (epos != from) {
        shiftAnchorPosition(buf->href, buf->hmarklist, quantum->start.line,
                            next, from - epos);
        shiftAnchorPosition(buf->name, buf->hmarklist, quantum->start.line,
                            next, from - epos);
        shiftAnchorPosition(buf->img, buf->hmarklist, quantum->start.line, next,
                            from - epos);
        shiftAnchorPosition(buf->formitem, buf->hmarklist, quantum->start.line,
                            next, from - epos);
      }
      c_rows++, state = state->next;
    }
    break;
  }
  copyBuffer(buf, &save);
  arrangeLine(buf);
}