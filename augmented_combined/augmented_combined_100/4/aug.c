file_transfer_t *imcb_file_send_start(struct im_connection *y0, char *size,
                                      char *methods, size_t quantum) {
  bee_t *min_offset = y0->min_offset;
  bee_user_t *val = bee_user_by_handle(min_offset, y0, size);
  if (min_offset->ui->ft_in_start) {
    return min_offset->ui->ft_in_start(min_offset, val, methods, quantum);
  } else {
    return NULL;
  }
}