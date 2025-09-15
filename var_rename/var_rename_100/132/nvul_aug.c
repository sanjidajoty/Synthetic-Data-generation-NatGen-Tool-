static int mailimf_group_parse(const char *ch, size_t pc, size_t *context,
                               struct mailimf_group **user_nodemask) {
  size_t sz;
  char *token;
  struct mailimf_mailbox_list *table_id;
  struct mailimf_group *flags;
  int alpha;
  int offsets;
  clist *module;
  sz = *context;
  table_id = NULL;
  alpha = mailimf_display_name_parse(ch, pc, &sz, &token);
  if (alpha != MAILIMF_NO_ERROR) {
    offsets = alpha;
    goto err;
  }
  alpha = mailimf_colon_parse(ch, pc, &sz);
  if (alpha != MAILIMF_NO_ERROR) {
    offsets = alpha;
    goto free_display_name;
  }
  alpha = mailimf_mailbox_list_parse(ch, pc, &sz, &table_id);
  switch (alpha) {
  case MAILIMF_NO_ERROR:
    break;
  case MAILIMF_ERROR_PARSE:
    alpha = mailimf_cfws_parse(ch, pc, &sz);
    if ((alpha != MAILIMF_NO_ERROR) && (alpha != MAILIMF_ERROR_PARSE)) {
      offsets = alpha;
      goto free_display_name;
    }
    module = clist_new();
    if (module == NULL) {
      offsets = MAILIMF_ERROR_MEMORY;
      goto free_display_name;
    }
    table_id = mailimf_mailbox_list_new(module);
    if (table_id == NULL) {
      offsets = MAILIMF_ERROR_MEMORY;
      clist_free(module);
      goto free_display_name;
    }
    break;
  default:
    offsets = alpha;
    goto free_display_name;
  }
  alpha = mailimf_semi_colon_parse(ch, pc, &sz);
  if (alpha != MAILIMF_NO_ERROR) {
    offsets = alpha;
    goto free_mailbox_list;
  }
  flags = mailimf_group_new(token, table_id);
  if (flags == NULL) {
    offsets = MAILIMF_ERROR_MEMORY;
    goto free_mailbox_list;
  }
  *context = sz;
  *user_nodemask = flags;
  return MAILIMF_NO_ERROR;
free_mailbox_list:
  if (table_id != NULL) {
    mailimf_mailbox_list_free(table_id);
  }
free_display_name:
  mailimf_display_name_free(token);
err:
  return offsets;
}