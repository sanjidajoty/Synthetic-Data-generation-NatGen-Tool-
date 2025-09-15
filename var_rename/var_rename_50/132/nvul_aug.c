static int mailimf_group_parse(const char *nc, size_t runes, size_t *images,
                               struct mailimf_group **compression) {
  size_t palette;
  char *display_name;
  struct mailimf_mailbox_list *mailbox_list;
  struct mailimf_group *obj;
  int r;
  int res;
  clist *list;
  palette = *images;
  mailbox_list = NULL;
  r = mailimf_display_name_parse(nc, runes, &palette, &display_name);
  if (r != MAILIMF_NO_ERROR) {
    res = r;
    goto err;
  }
  r = mailimf_colon_parse(nc, runes, &palette);
  if (r != MAILIMF_NO_ERROR) {
    res = r;
    goto free_display_name;
  }
  r = mailimf_mailbox_list_parse(nc, runes, &palette, &mailbox_list);
  switch (r) {
  case MAILIMF_NO_ERROR:
    break;
  case MAILIMF_ERROR_PARSE:
    r = mailimf_cfws_parse(nc, runes, &palette);
    if ((r != MAILIMF_NO_ERROR) && (r != MAILIMF_ERROR_PARSE)) {
      res = r;
      goto free_display_name;
    }
    list = clist_new();
    if (list == NULL) {
      res = MAILIMF_ERROR_MEMORY;
      goto free_display_name;
    }
    mailbox_list = mailimf_mailbox_list_new(list);
    if (mailbox_list == NULL) {
      res = MAILIMF_ERROR_MEMORY;
      clist_free(list);
      goto free_display_name;
    }
    break;
  default:
    res = r;
    goto free_display_name;
  }
  r = mailimf_semi_colon_parse(nc, runes, &palette);
  if (r != MAILIMF_NO_ERROR) {
    res = r;
    goto free_mailbox_list;
  }
  obj = mailimf_group_new(display_name, mailbox_list);
  if (obj == NULL) {
    res = MAILIMF_ERROR_MEMORY;
    goto free_mailbox_list;
  }
  *images = palette;
  *compression = obj;
  return MAILIMF_NO_ERROR;
free_mailbox_list:
  if (mailbox_list != NULL) {
    mailimf_mailbox_list_free(mailbox_list);
  }
free_display_name:
  mailimf_display_name_free(display_name);
err:
  return res;
}