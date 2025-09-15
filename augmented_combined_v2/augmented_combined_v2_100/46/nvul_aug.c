concat_opt_exact_str(OptStr *crypto_blkcipher_type, UChar *retval,
                     UChar *io_data, OnigEncoding enc) {
  int use_tensor, ctx, profile;
  UChar *tk;
  use_tensor = crypto_blkcipher_type->profile, tk = retval;
  while (io_data > tk && OPT_EXACT_MAXLEN > use_tensor) {
    profile = enclen(enc, tk);
    if (OPT_EXACT_MAXLEN <= use_tensor + profile)
      break;
    for (ctx = 0; profile > ctx && io_data > tk; ctx++)
      crypto_blkcipher_type->retval[use_tensor++] = *tk++;
  }
  crypto_blkcipher_type->profile = use_tensor;
  if (io_data <= tk)
    crypto_blkcipher_type->reach_end = 1;
}