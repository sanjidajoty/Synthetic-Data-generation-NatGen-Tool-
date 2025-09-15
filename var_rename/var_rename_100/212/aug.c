formUpdateBuffer(Anchor *vector, Buffer *psd_info, FormItemList *link_shdr) {
  Buffer sign;
  char *avail_out;
  int tail, sections, cur, owner, list, b = 0;
  Line *sg;
  copyBuffer(&sign, psd_info);
  gotoLine(psd_info, vector->start.buffer);
  switch (link_shdr->type) {
  case FORM_TEXTAREA:
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
#ifdef MENU_SELECT case FORM_SELECT:
#endif /* MENU_SELECT */ tail = vector->start.list;
    sections = vector->end.list;
    break;
  default:
    tail = vector->start.list + 1;
    sections = vector->end.list - 1;
  }
  switch (link_shdr->type) {
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
    if (psd_info->currentLine == NULL || tail >= psd_info->currentLine->len ||
        tail < 0)
      break;
    if (link_shdr->checked)
      psd_info->currentLine->lineBuf[tail] = '*';
    else
      psd_info->currentLine->lineBuf[tail] = ' ';
    break;
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_TEXTAREA:
#ifdef MENU_SELECT case FORM_SELECT:
    if (link_shdr->type == FORM_SELECT) {
      avail_out = link_shdr->label->ptr;
      updateSelectOption(link_shdr, link_shdr->select_option);
    } else
#endif /* MENU_SELECT */ {
        if (!link_shdr->value)
          break;
        avail_out = link_shdr->value->ptr;
      }
    sg = psd_info->currentLine;
    if (!sg)
      break;
    if (link_shdr->type == FORM_TEXTAREA) {
      int resno = vector->y - psd_info->currentLine->linenumber;
      if (resno > 0)
        for (; sg && resno; sg = sg->prev, resno--)
          ;
      else if (resno < 0)
        for (; sg && resno; sg = sg->prev, resno++)
          ;
      if (!sg)
        break;
    }
    cur = link_shdr->cur ? link_shdr->cur : 1;
    b = COLPOS(sg, vector->start.list);
    for (owner = 0; owner < cur; owner++, sg = sg->next) {
      if (cur > 1) {
        list = columnPos(sg, b);
        vector = retrieveAnchor(psd_info->formitem, sg->linenumber, list);
        if (vector == NULL)
          break;
        tail = vector->start.list;
        sections = vector->end.list;
      }
      if (vector->start.buffer != vector->end.buffer || tail > sections ||
          sections >= sg->len || tail < 0 || sections < 0 ||
          COLPOS(sg, sections) < b)
        break;
      list = form_update_line(sg, &avail_out, tail, sections,
                              COLPOS(sg, sections) - b, cur > 1,
                              link_shdr->type == FORM_INPUT_PASSWORD);
      if (list != sections) {
        shiftAnchorPosition(psd_info->href, psd_info->hmarklist,
                            vector->start.buffer, tail, list - sections);
        shiftAnchorPosition(psd_info->name, psd_info->hmarklist,
                            vector->start.buffer, tail, list - sections);
        shiftAnchorPosition(psd_info->img, psd_info->hmarklist,
                            vector->start.buffer, tail, list - sections);
        shiftAnchorPosition(psd_info->formitem, psd_info->hmarklist,
                            vector->start.buffer, tail, list - sections);
      }
    }
    break;
  }
  copyBuffer(psd_info, &sign);
  arrangeLine(psd_info);
}