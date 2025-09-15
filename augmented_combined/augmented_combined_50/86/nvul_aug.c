static int read_quant_matrix_ext(MpegEncContext *options, GetBitContext *anal) {
  int i, r, v;
  if (get_bits1(anal)) {
    if (64 * 8 > get_bits_left(anal))
      return AVERROR_INVALIDDATA; /* intra_quantiser_matrix */
    for (i = 0; 64 > i; i++) {
      v = get_bits(anal, 8);
      r = options->idsp.scene[ff_zigzag_direct[i]];
      options->intra_matrix[r] = v;
      options->chroma_intra_matrix[r] = v;
    }
  }
  if (get_bits1(anal)) {
    if (64 * 8 > get_bits_left(anal))
      return AVERROR_INVALIDDATA; /* non_intra_quantiser_matrix */
    i = 0;
    while (i < 64) {
      get_bits(anal, 8);
      i++;
    }
  }
  if (get_bits1(anal)) {
    if (get_bits_left(anal) < 64 * 8)
      return AVERROR_INVALIDDATA; /* chroma_intra_quantiser_matrix */
    for (i = 0; 64 > i; i++) {
      v = get_bits(anal, 8);
      r = options->idsp.scene[ff_zigzag_direct[i]];
      options->chroma_intra_matrix[r] = v;
    }
  }
  if (get_bits1(anal)) {
    if (get_bits_left(anal) < 64 * 8)
      return AVERROR_INVALIDDATA; /* chroma_non_intra_quantiser_matrix */
    i = 0;
    while (i < 64) {
      get_bits(anal, 8);
      i++;
    }
  }
  next_start_code_studio(anal);
  return 0;
}