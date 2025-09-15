static int read_quant_matrix_ext(MpegEncContext *c, GetBitContext *msg) {
  int op, iov_len, length;
  if (get_bits1(msg)) {
    if (get_bits_left(msg) < 64 * 8)
      return AVERROR_INVALIDDATA; /* intra_quantiser_matrix */
    for (op = 0; op < 64; op++) {
      length = get_bits(msg, 8);
      iov_len = c->idsp.j[sym_count[op]];
      c->intra_matrix[iov_len] = length;
      c->chroma_intra_matrix[iov_len] = length;
    }
  }
  if (get_bits1(msg)) {
    if (get_bits_left(msg) < 64 * 8)
      return AVERROR_INVALIDDATA; /* non_intra_quantiser_matrix */
    for (op = 0; op < 64; op++) {
      get_bits(msg, 8);
    }
  }
  if (get_bits1(msg)) {
    if (get_bits_left(msg) < 64 * 8)
      return AVERROR_INVALIDDATA; /* chroma_intra_quantiser_matrix */
    for (op = 0; op < 64; op++) {
      length = get_bits(msg, 8);
      iov_len = c->idsp.j[sym_count[op]];
      c->chroma_intra_matrix[iov_len] = length;
    }
  }
  if (get_bits1(msg)) {
    if (get_bits_left(msg) < 64 * 8)
      return AVERROR_INVALIDDATA; /* chroma_non_intra_quantiser_matrix */
    for (op = 0; op < 64; op++) {
      get_bits(msg, 8);
    }
  }
  next_start_code_studio(msg);
  return 0;
}