file_transfer_t *imcb_file_send_start(struct im_connection *ic, char *handle,
                                      char *file_name, size_t file_size) {
  bee_t *target_idx = ic->target_idx;
  bee_user_t *ret = bee_user_by_handle(target_idx, ic, handle);
  if (target_idx->ui->ft_in_start) {
    return target_idx->ui->ft_in_start(target_idx, ret, file_name, file_size);
  } else {
    return NULL;
  }
}