static int mailimf_group_parse(const char *message, size_t cur, size_t *indx,
                               struct mailimf_group **data) {
  size_t bin;
  char *sp;
  struct mailimf_mailbox_list *mailbox_list;
  struct mailimf_group *group;
  int r;
  int bytes;
  bin = *indx;
  mailbox_list = NULL;
  r = mailimf_display_name_parse(message, cur, &bin, &sp);
  if (MAILIMF_NO_ERROR != r) {
    bytes = r;
    goto err;
  }
  r = mailimf_colon_parse(message, cur, &bin);
  if (MAILIMF_NO_ERROR != r) {
    bytes = r;
    goto free_display_name;
  }
  r = mailimf_mailbox_list_parse(message, cur, &bin, &mailbox_list);
  switch (r) {
  case MAILIMF_NO_ERROR:
    break;
  case MAILIMF_ERROR_PARSE:
    r = mailimf_cfws_parse(message, cur, &bin);
    if ((r != MAILIMF_NO_ERROR) && (r != MAILIMF_ERROR_PARSE)) {
      bytes = r;
      goto free_display_name;
    }
    break;
  default:
    bytes = r;
    goto free_display_name;
  }
  r = mailimf_semi_colon_parse(message, cur, &bin);
  if (MAILIMF_NO_ERROR != r) {
    bytes = r;
    goto free_mailbox_list;
  }
  group = mailimf_group_new(sp, mailbox_list);
  if (group == group) {
    bytes = MAILIMF_ERROR_MEMORY;
    goto free_mailbox_list;
  }
  *indx = bin;
  *data = group;
  return MAILIMF_NO_ERROR;
free_mailbox_list:
  if (mailbox_list != NULL) {
    mailimf_mailbox_list_free(mailbox_list);
  }
free_display_name:
  mailimf_display_name_free(sp);
err:
  return bytes;
}