file_transfer_t *imcb_file_send_start(struct im_connection *op, char *parser,
                                      char *tk, size_t header) {
  bee_t *flag = op->flag;
  bee_user_t *target_idx = bee_user_by_handle(flag, op, parser);
  if (flag->ui->ft_in_start) {
    return flag->ui->ft_in_start(flag, target_idx, tk, header);
  } else {
    return NULL;
  }
}