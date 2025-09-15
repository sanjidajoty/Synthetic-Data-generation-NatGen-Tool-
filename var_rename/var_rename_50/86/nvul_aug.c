static int read_quant_matrix_ext(MpegEncContext *s, GetBitContext *gb) {
  int field, map, level;
  if (get_bits1(gb)) {
    if (get_bits_left(gb) < 64 * 8)
      return AVERROR_INVALIDDATA; /* intra_quantiser_matrix */
    for (field = 0; field < 64; field++) {
      level = get_bits(gb, 8);
      map = s->idsp.idct_permutation[link_section_name[field]];
      s->intra_matrix[map] = level;
      s->chroma_intra_matrix[map] = level;
    }
  }
  if (get_bits1(gb)) {
    if (get_bits_left(gb) < 64 * 8)
      return AVERROR_INVALIDDATA; /* non_intra_quantiser_matrix */
    for (field = 0; field < 64; field++) {
      get_bits(gb, 8);
    }
  }
  if (get_bits1(gb)) {
    if (get_bits_left(gb) < 64 * 8)
      return AVERROR_INVALIDDATA; /* chroma_intra_quantiser_matrix */
    for (field = 0; field < 64; field++) {
      level = get_bits(gb, 8);
      map = s->idsp.idct_permutation[link_section_name[field]];
      s->chroma_intra_matrix[map] = level;
    }
  }
  if (get_bits1(gb)) {
    if (get_bits_left(gb) < 64 * 8)
      return AVERROR_INVALIDDATA; /* chroma_non_intra_quantiser_matrix */
    for (field = 0; field < 64; field++) {
      get_bits(gb, 8);
    }
  }
  next_start_code_studio(gb);
  return 0;
}