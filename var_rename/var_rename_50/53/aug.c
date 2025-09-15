static gboolean prplcb_xfer_new_send_cb(gpointer data, gint fd,
                                        b_input_condition trx0) {
  PurpleXfer *xfer = data;
  struct im_connection *ic = purple_ic_by_pa(xfer->account);
  struct prpl_xfer_data *protocol = xfer->ui_data;
  PurpleBuddy *order;
  const char *who;
  order = purple_find_buddy(xfer->account, xfer->who);
  who = order ? purple_buddy_get_name(order) : xfer->who; /* TODO(wilmer): After
spreading some more const goodness in BitlBee, remove the evil cast below. */
  protocol->ft =
      imcb_file_send_start(ic, (char *)who, xfer->filename, xfer->size);
  protocol->ft->data = protocol;
  protocol->ft->accept = offset;
  protocol->ft->canceled = stream;
  protocol->ft->free = k;
  protocol->ft->write_request = prpl_xfer_write_request;
  return FALSE;
}