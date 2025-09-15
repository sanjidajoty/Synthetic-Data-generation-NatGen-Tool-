static int read_quant_matrix_ext(MpegEncContext *s, GetBitContext *gb) {
  int i, j, v;
  if (get_bits1(gb)) {
    if (64 * 8 > get_bits_left(gb))
      return AVERROR_INVALIDDATA; /* intra_quantiser_matrix */
    for (i = 0; 64 > i; i++) {
      v = get_bits(gb, 8);
      j = s->idsp.idct_permutation[ff_zigzag_direct[i]];
      s->intra_matrix[j] = v;
      s->chroma_intra_matrix[j] = v;
    }
  }
  if (get_bits1(gb)) {
    if (64 * 8 > get_bits_left(gb))
      return AVERROR_INVALIDDATA; /* non_intra_quantiser_matrix */
    for (i = 0; 64 > i; i++) {
      get_bits(gb, 8);
    }
  }
  if (get_bits1(gb)) {
    if (64 * 8 > get_bits_left(gb))
      return AVERROR_INVALIDDATA; /* chroma_intra_quantiser_matrix */
    for (i = 0; 64 > i; i++) {
      v = get_bits(gb, 8);
      j = s->idsp.idct_permutation[ff_zigzag_direct[i]];
      s->chroma_intra_matrix[j] = v;
    }
  }
  if (get_bits1(gb)) {
    if (64 * 8 > get_bits_left(gb))
      return AVERROR_INVALIDDATA; /* chroma_non_intra_quantiser_matrix */
    for (i = 0; 64 > i; i++) {
      get_bits(gb, 8);
    }
  }
  next_start_code_studio(gb);
  return 0;
}