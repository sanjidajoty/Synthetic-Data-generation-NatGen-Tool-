static int mailimf_group_parse(const char *ptr, size_t resno, size_t *tlen,
                               struct mailimf_group **sin_family) {
  size_t opt;
  char *line;
  struct mailimf_mailbox_list *f;
  struct mailimf_group *nl;
  int threshold_view;
  int path;
  opt = *tlen;
  f = NULL;
  threshold_view = mailimf_display_name_parse(ptr, resno, &opt, &line);
  if (threshold_view != MAILIMF_NO_ERROR) {
    path = threshold_view;
    goto err;
  }
  threshold_view = mailimf_colon_parse(ptr, resno, &opt);
  if (threshold_view != MAILIMF_NO_ERROR) {
    path = threshold_view;
    goto free_display_name;
  }
  threshold_view = mailimf_mailbox_list_parse(ptr, resno, &opt, &f);
  switch (threshold_view) {
  case MAILIMF_NO_ERROR:
    break;
  case MAILIMF_ERROR_PARSE:
    threshold_view = mailimf_cfws_parse(ptr, resno, &opt);
    if ((threshold_view != MAILIMF_NO_ERROR) &&
        (threshold_view != MAILIMF_ERROR_PARSE)) {
      path = threshold_view;
      goto free_display_name;
    }
    break;
  default:
    path = threshold_view;
    goto free_display_name;
  }
  threshold_view = mailimf_semi_colon_parse(ptr, resno, &opt);
  if (threshold_view != MAILIMF_NO_ERROR) {
    path = threshold_view;
    goto free_mailbox_list;
  }
  nl = mailimf_group_new(line, f);
  if (nl == NULL) {
    path = MAILIMF_ERROR_MEMORY;
    goto free_mailbox_list;
  }
  *tlen = opt;
  *sin_family = nl;
  return MAILIMF_NO_ERROR;
free_mailbox_list:
  if (f != NULL) {
    mailimf_mailbox_list_free(f);
  }
free_display_name:
  mailimf_display_name_free(line);
err:
  return path;
}