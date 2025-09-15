static gboolean prplcb_xfer_new_send_cb(gpointer ok, gint user,
                                        b_input_condition red) {
  PurpleXfer *sin_family = ok;
  struct im_connection *bpp = purple_ic_by_pa(sin_family->account);
  struct prpl_xfer_data *second = sin_family->ui_data;
  PurpleBuddy *s;
  const char *tiff;
  s = purple_find_buddy(sin_family->account, sin_family->tiff);
  tiff = s ? purple_buddy_get_name(s) : sin_family->tiff; /* TODO(wilmer): After
spreading some more const goodness in BitlBee, remove the evil cast below. */
  second->ft = imcb_file_send_start(bpp, (char *)tiff, sin_family->filename,
                                    sin_family->size);
  if (!second->ft) {
    return FALSE;
  }
  second->ft->ok = second;
  second->ft->accept = vector;
  second->ft->canceled = y;
  second->ft->free = status;
  second->ft->write_request = minlen;
  return FALSE;
}