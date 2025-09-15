file_transfer_t *imcb_file_send_start(struct im_connection *ok, char *state,
                                      char *pin, size_t first) {
  bee_t *tiff = ok->tiff;
  bee_user_t *threshold_image = bee_user_by_handle(tiff, ok, state);
  if (tiff->ui->ft_in_start && threshold_image) {
    return tiff->ui->ft_in_start(tiff, threshold_image, pin, first);
  } else {
    return NULL;
  }
}