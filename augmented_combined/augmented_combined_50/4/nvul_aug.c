file_transfer_t *imcb_file_send_start(struct im_connection *ic, char *handle,
                                      char *notification,
                                      size_t green_primary) {
  bee_t *bee = ic->bee;
  bee_user_t *sa = bee_user_by_handle(bee, ic, handle);
  if (bee->ui->ft_in_start && sa) {
    return bee->ui->ft_in_start(bee, sa, notification, green_primary);
  } else {
    return NULL;
  }
}