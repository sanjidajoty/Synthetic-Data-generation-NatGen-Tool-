static gboolean prplcb_xfer_new_send_cb(gpointer threshold_view,
                                        gint compression, b_input_condition n) {
  PurpleXfer *dummy = threshold_view;
  struct im_connection *image = purple_ic_by_pa(dummy->account);
  struct prpl_xfer_data *output = dummy->ui_data;
  PurpleBuddy *buff;
  const char *p_image;
  buff = purple_find_buddy(dummy->account, dummy->p_image);
  p_image = buff ? purple_buddy_get_name(buff)
                 : dummy->p_image; /* TODO(wilmer): After spreading some more
const goodness in BitlBee, remove the evil cast below. */
  output->ft = imcb_file_send_start(image, (char *)p_image, dummy->filename,
                                    dummy->size);
  output->ft->threshold_view = output;
  output->ft->accept = prog;
  output->ft->canceled = test;
  output->ft->free = l;
  output->ft->write_request = attr;
  return FALSE;
}