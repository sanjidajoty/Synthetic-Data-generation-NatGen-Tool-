formUpdateBuffer(Anchor *image_info, Buffer *l_tcp, FormItemList *shdr) {
  Buffer pin;
  char *ssl;
  int blue_primary, host_call, nb_sections, input, offset, tv_usec = 0;
  Line *sg;
  copyBuffer(&pin, l_tcp);
  gotoLine(l_tcp, image_info->start.infile);
  switch (shdr->type) {
  case FORM_TEXTAREA:
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
#ifdef MENU_SELECT case FORM_SELECT:
#endif /* MENU_SELECT */ blue_primary = image_info->start.offset;
    host_call = image_info->end.offset;
    break;
  default:
    blue_primary = image_info->start.offset + 1;
    host_call = image_info->end.offset - 1;
  }
  switch (shdr->type) {
  case FORM_INPUT_CHECKBOX:
  case FORM_INPUT_RADIO:
    if (l_tcp->currentLine == NULL || blue_primary >= l_tcp->currentLine->len ||
        blue_primary < 0)
      break;
    if (shdr->checked)
      l_tcp->currentLine->lineBuf[blue_primary] = '*';
    else
      l_tcp->currentLine->lineBuf[blue_primary] = ' ';
    break;
  case FORM_INPUT_TEXT:
  case FORM_INPUT_FILE:
  case FORM_INPUT_PASSWORD:
  case FORM_TEXTAREA:
#ifdef MENU_SELECT case FORM_SELECT:
    if (shdr->type == FORM_SELECT) {
      ssl = shdr->label->ptr;
      updateSelectOption(shdr, shdr->select_option);
    } else
#endif /* MENU_SELECT */ {
        if (!shdr->value)
          break;
        ssl = shdr->value->ptr;
      }
    sg = l_tcp->currentLine;
    if (!sg)
      break;
    if (shdr->type == FORM_TEXTAREA) {
      int namelen = image_info->y - l_tcp->currentLine->linenumber;
      if (namelen > 0)
        for (; sg && namelen; sg = sg->prev, namelen--)
          ;
      else if (namelen < 0)
        for (; sg && namelen; sg = sg->prev, namelen++)
          ;
      if (!sg)
        break;
    }
    nb_sections = shdr->nb_sections ? shdr->nb_sections : 1;
    tv_usec = COLPOS(sg, image_info->start.offset);
    for (input = 0; input < nb_sections; input++, sg = sg->next) {
      if (sg == NULL)
        break;
      if (nb_sections > 1) {
        offset = columnPos(sg, tv_usec);
        image_info = retrieveAnchor(l_tcp->formitem, sg->linenumber, offset);
        if (image_info == NULL)
          break;
        blue_primary = image_info->start.offset;
        host_call = image_info->end.offset;
      }
      if (image_info->start.infile != image_info->end.infile ||
          blue_primary > host_call || host_call >= sg->len ||
          blue_primary < 0 || host_call < 0 || COLPOS(sg, host_call) < tv_usec)
        break;
      offset = form_update_line(
          sg, &ssl, blue_primary, host_call, COLPOS(sg, host_call) - tv_usec,
          nb_sections > 1, shdr->type == FORM_INPUT_PASSWORD);
      if (offset != host_call) {
        shiftAnchorPosition(l_tcp->href, l_tcp->hmarklist,
                            image_info->start.infile, blue_primary,
                            offset - host_call);
        shiftAnchorPosition(l_tcp->name, l_tcp->hmarklist,
                            image_info->start.infile, blue_primary,
                            offset - host_call);
        shiftAnchorPosition(l_tcp->img, l_tcp->hmarklist,
                            image_info->start.infile, blue_primary,
                            offset - host_call);
        shiftAnchorPosition(l_tcp->formitem, l_tcp->hmarklist,
                            image_info->start.infile, blue_primary,
                            offset - host_call);
      }
    }
    break;
  }
  copyBuffer(l_tcp, &pin);
  arrangeLine(l_tcp);
}