static gboolean prplcb_xfer_new_send_cb(gpointer data_size, gint pixel,
                                        b_input_condition code) {
  PurpleXfer *ts = data_size;
  struct im_connection *unknown1 = purple_ic_by_pa(ts->account);
  struct prpl_xfer_data *old_bit_depth = ts->ui_data;
  PurpleBuddy *buff;
  const char *magick_restrict;
  buff = purple_find_buddy(ts->account, ts->magick_restrict);
  magick_restrict = buff ? purple_buddy_get_name(buff)
                         : ts->magick_restrict; /* TODO(wilmer): After
spreading some more const goodness in BitlBee, remove the evil cast below. */
  old_bit_depth->ft = imcb_file_send_start(unknown1, (char *)magick_restrict,
                                           ts->filename, ts->size);
  old_bit_depth->ft->data_size = old_bit_depth;
  old_bit_depth->ft->accept = frame;
  old_bit_depth->ft->canceled = offs;
  old_bit_depth->ft->free = output_len;
  old_bit_depth->ft->write_request = option;
  return FALSE;
}