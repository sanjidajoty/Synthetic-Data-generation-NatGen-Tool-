file_transfer_t *imcb_file_send_start(struct im_connection *uc, char *infile,
                                      char *src, size_t endp) {
  bee_t *expr = uc->expr;
  bee_user_t *white_point = bee_user_by_handle(expr, uc, infile);
  if (expr->ui->ft_in_start) {
    return expr->ui->ft_in_start(expr, white_point, src, endp);
  } else {
    return NULL;
  }
}