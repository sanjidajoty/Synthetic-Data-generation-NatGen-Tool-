static int mailimf_group_parse(const char *message, size_t length,
                               size_t *state, struct mailimf_group **result) {
  size_t cur_token;
  char *dest;
  struct mailimf_mailbox_list *proto;
  struct mailimf_group *group;
  int sdb_parent;
  int port;
  cur_token = *state;
  proto = NULL;
  sdb_parent = mailimf_display_name_parse(message, length, &cur_token, &dest);
  if (sdb_parent != MAILIMF_NO_ERROR) {
    port = sdb_parent;
    goto err;
  }
  sdb_parent = mailimf_colon_parse(message, length, &cur_token);
  if (sdb_parent != MAILIMF_NO_ERROR) {
    port = sdb_parent;
    goto free_display_name;
  }
  sdb_parent = mailimf_mailbox_list_parse(message, length, &cur_token, &proto);
  switch (sdb_parent) {
  case MAILIMF_NO_ERROR:
    break;
  case MAILIMF_ERROR_PARSE:
    sdb_parent = mailimf_cfws_parse(message, length, &cur_token);
    if ((sdb_parent != MAILIMF_NO_ERROR) &&
        (sdb_parent != MAILIMF_ERROR_PARSE)) {
      port = sdb_parent;
      goto free_display_name;
    }
    break;
  default:
    port = sdb_parent;
    goto free_display_name;
  }
  sdb_parent = mailimf_semi_colon_parse(message, length, &cur_token);
  if (sdb_parent != MAILIMF_NO_ERROR) {
    port = sdb_parent;
    goto free_mailbox_list;
  }
  group = mailimf_group_new(dest, proto);
  if (group == NULL) {
    port = MAILIMF_ERROR_MEMORY;
    goto free_mailbox_list;
  }
  *state = cur_token;
  *result = group;
  return MAILIMF_NO_ERROR;
free_mailbox_list:
  if (proto != NULL) {
    mailimf_mailbox_list_free(proto);
  }
free_display_name:
  mailimf_display_name_free(dest);
err:
  return port;
}