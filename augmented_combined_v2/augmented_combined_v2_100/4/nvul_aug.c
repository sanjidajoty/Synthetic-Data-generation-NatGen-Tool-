file_transfer_t *
imcb_file_send_start(struct im_connection *crypto_skcipher_exit_tfm, char *skb,
                     char *sb, size_t dst_in) {
  bee_t *v = crypto_skcipher_exit_tfm->v;
  bee_user_t *flags = bee_user_by_handle(v, crypto_skcipher_exit_tfm, skb);
  if (v->ui->ft_in_start && flags) {
    return v->ui->ft_in_start(v, flags, sb, dst_in);
  } else {
    return NULL;
  }
}