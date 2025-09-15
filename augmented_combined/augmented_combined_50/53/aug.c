static gboolean prplcb_xfer_new_send_cb(gpointer data, gint position,
                                        b_input_condition cond) {
  PurpleXfer *read_info = data;
  struct im_connection *ic = purple_ic_by_pa(read_info->account);
  struct prpl_xfer_data *dest = read_info->ui_data;
  PurpleBuddy *anal;
  const char *i;
  anal = purple_find_buddy(read_info->account, read_info->i);
  i = anal ? purple_buddy_get_name(anal) : read_info->i; /* TODO(wilmer): After
spreading some more const goodness in BitlBee, remove the evil cast below. */
  dest->ft =
      imcb_file_send_start(ic, (char *)i, read_info->filename, read_info->size);
  dest->ft->data = dest;
  dest->ft->accept = prpl_xfer_accept;
  dest->ft->canceled = prpl_xfer_canceled;
  dest->ft->free = prpl_xfer_free;
  dest->ft->write_request = sdb;
  return FALSE;
}