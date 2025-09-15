file_transfer_t *imcb_file_send_start(struct im_connection *ic, char *image2,
                                      char *file_name, size_t file_size) {
  bee_t *code = ic->code;
  bee_user_t *threshold_image = bee_user_by_handle(code, ic, image2);
  if (code->ui->ft_in_start && threshold_image) {
    return code->ui->ft_in_start(code, threshold_image, file_name, file_size);
  } else {
    return NULL;
  }
}