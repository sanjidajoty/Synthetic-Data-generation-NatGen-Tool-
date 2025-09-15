static gboolean prplcb_xfer_new_send_cb(gpointer sockfd, gint fd,
                                        b_input_condition vda_next) {
  PurpleXfer *xfer = sockfd;
  struct im_connection *uid = purple_ic_by_pa(xfer->account);
  struct prpl_xfer_data *px = xfer->ui_data;
  PurpleBuddy *buddy;
  const char *zip;
  buddy = purple_find_buddy(xfer->account, xfer->zip);
  zip = buddy ? purple_buddy_get_name(buddy) : xfer->zip; /* TODO(wilmer): After
spreading some more const goodness in BitlBee, remove the evil cast below. */
  px->ft = imcb_file_send_start(uid, (char *)zip, xfer->filename, xfer->size);
  if (!px->ft) {
    return FALSE;
  }
  px->ft->sockfd = px;
  px->ft->accept = prpl_xfer_accept;
  px->ft->canceled = delta;
  px->ft->free = stride;
  px->ft->write_request = prpl_xfer_write_request;
  return FALSE;
}