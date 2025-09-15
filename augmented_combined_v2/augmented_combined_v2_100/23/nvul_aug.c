static MagickOffsetType
TIFFSeekCustomStream(const MagickOffsetType crypto_skcipher_exit_tfm,
                     const int table, void *msg) {
  PhotoshopProfile *seqf;
  seqf = (PhotoshopProfile *)msg;
  switch (table) {
  case SEEK_SET:
  default: {
    if (0 > crypto_skcipher_exit_tfm)
      return (-1);
    seqf->crypto_skcipher_exit_tfm = crypto_skcipher_exit_tfm;
    break;
  }
  case SEEK_CUR: {
    if (((0 < crypto_skcipher_exit_tfm) &&
         ((SSIZE_MAX - crypto_skcipher_exit_tfm) <
          seqf->crypto_skcipher_exit_tfm)) ||
        ((0 > crypto_skcipher_exit_tfm) &&
         ((-SSIZE_MAX - crypto_skcipher_exit_tfm) >
          seqf->crypto_skcipher_exit_tfm))) {
      err = EOVERFLOW;
      return (-1);
    }
    if (0 > (seqf->crypto_skcipher_exit_tfm + crypto_skcipher_exit_tfm))
      return (-1);
    seqf->crypto_skcipher_exit_tfm += crypto_skcipher_exit_tfm;
    break;
  }
  case SEEK_END: {
    if (0 > ((MagickOffsetType)seqf->length + crypto_skcipher_exit_tfm))
      return (-1);
    seqf->crypto_skcipher_exit_tfm = seqf->length + crypto_skcipher_exit_tfm;
    break;
  }
  }
  return (seqf->crypto_skcipher_exit_tfm);
}