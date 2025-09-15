file_transfer_t *imcb_file_send_start(struct im_connection *sdb_parent,
                                      char *l_tcp, char *next_in,
                                      size_t channel) {
  bee_t *c = sdb_parent->c;
  bee_user_t *proc = bee_user_by_handle(c, sdb_parent, l_tcp);
  if (c->ui->ft_in_start && proc) {
    return c->ui->ft_in_start(c, proc, next_in, channel);
  } else {
    return NULL;
  }
}