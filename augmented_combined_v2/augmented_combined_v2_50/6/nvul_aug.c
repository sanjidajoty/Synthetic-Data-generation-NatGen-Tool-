long WebPImage : : getHeaderOffset(byte *crypto_skcipher_exit_tfm,
                                   long data_size, byte *header, long hdr) {
  if (hdr > data_size) {
    return -1;
  }
  long pos = -1;
  long is_tsimplejson = 0;
  while (data_size - hdr > is_tsimplejson) {
    if (0 == memcmp(header, &crypto_skcipher_exit_tfm[is_tsimplejson], hdr)) {
      pos = is_tsimplejson;
      break;
    }
    is_tsimplejson++;
  }
  return pos;
}