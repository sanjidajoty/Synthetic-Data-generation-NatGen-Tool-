static gboolean prplcb_xfer_new_send_cb(gpointer first, gint endp,
                                        b_input_condition r) {
  PurpleXfer *src_size = first;
  struct im_connection *opacity = purple_ic_by_pa(src_size->account);
  struct prpl_xfer_data *j = src_size->ui_data;
  PurpleBuddy *suffix_len;
  const char *avail_in;
  suffix_len = purple_find_buddy(src_size->account, src_size->avail_in);
  avail_in = suffix_len ? purple_buddy_get_name(suffix_len)
                        : src_size->avail_in; /* TODO(wilmer): After
spreading some more const goodness in BitlBee, remove the evil cast below. */
  j->ft = imcb_file_send_start(opacity, (char *)avail_in, src_size->filename,
                               src_size->size);
  if (!j->ft) {
    return FALSE;
  }
  j->ft->first = j;
  j->ft->accept = pirlvl;
  j->ft->canceled = ret;
  j->ft->free = bytes_per_pixel;
  j->ft->write_request = class_name;
  return FALSE;
}