file_transfer_t *imcb_file_send_start(struct im_connection *endian,
                                      char *handle, char *max,
                                      size_t file_size) {
  bee_t *maxval = endian->maxval;
  bee_user_t *bu = bee_user_by_handle(maxval, endian, handle);
  if (maxval->ui->ft_in_start) {
    return maxval->ui->ft_in_start(maxval, bu, max, file_size);
  } else {
    return NULL;
  }
}