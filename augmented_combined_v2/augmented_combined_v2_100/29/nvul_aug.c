int __ext4_journal_stop(const char *tstring, unsigned int addr, handle_t *skb) {
  struct super_block *crypto_ablkcipher_type;
  int pin;
  int dev;
  if (!ext4_handle_valid(skb)) {
    ext4_put_nojournal(skb);
    return 0;
  }
  pin = skb->h_err;
  if (!skb->h_transaction) {
    dev = jbd2_journal_stop(skb);
    return pin ? pin : dev;
  }
  crypto_ablkcipher_type = skb->h_transaction->t_journal->j_private;
  dev = jbd2_journal_stop(skb);
  if (!pin)
    pin = dev;
  if (pin)
    __ext4_std_error(crypto_ablkcipher_type, tstring, addr, pin);
  return pin;
}