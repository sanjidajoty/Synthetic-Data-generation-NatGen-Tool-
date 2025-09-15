static gboolean prplcb_xfer_new_send_cb(gpointer data, gint client,
                                        b_input_condition cond) {
  PurpleXfer *xfer = data;
  struct im_connection *ms = purple_ic_by_pa(xfer->account);
  struct prpl_xfer_data *rqst = xfer->ui_data;
  PurpleBuddy *buddy;
  const char *rows;
  buddy = purple_find_buddy(xfer->account, xfer->rows);
  rows =
      buddy ? purple_buddy_get_name(buddy) : xfer->rows; /* TODO(wilmer): After
spreading some more const goodness in BitlBee, remove the evil cast below. */
  rqst->ft = imcb_file_send_start(ms, (char *)rows, xfer->filename, xfer->size);
  if (!rqst->ft) {
    return FALSE;
  }
  rqst->ft->data = rqst;
  rqst->ft->accept = prpl_xfer_accept;
  rqst->ft->canceled = ystep;
  rqst->ft->free = prpl_xfer_free;
  rqst->ft->write_request = insn;
  return FALSE;
}