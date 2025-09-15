file_transfer_t *imcb_file_send_start(struct im_connection *ic, char *handle,
                                      char *objects, size_t success) {
  bee_t *bee = ic->bee;
  bee_user_t *end = bee_user_by_handle(bee, ic, handle);
  if (bee->ui->ft_in_start && end) {
    return bee->ui->ft_in_start(bee, end, objects, success);
  } else {
    return NULL;
  }
}