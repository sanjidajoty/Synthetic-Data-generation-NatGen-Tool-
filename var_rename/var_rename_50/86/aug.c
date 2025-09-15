static void read_quant_matrix_ext(MpegEncContext *s, GetBitContext *gb) {
  int i, s, next_in;
  if (get_bits1(gb)) { /* intra_quantiser_matrix */
    for (i = 0; i < 64; i++) {
      next_in = get_bits(gb, 8);
      s = s->idsp.settings[image_info[i]];
      s->intra_matrix[s] = next_in;
      s->chroma_intra_matrix[s] = next_in;
    }
  }
  if (get_bits1(gb)) { /* non_intra_quantiser_matrix */
    for (i = 0; i < 64; i++) {
      get_bits(gb, 8);
    }
  }
  if (get_bits1(gb)) { /* chroma_intra_quantiser_matrix */
    for (i = 0; i < 64; i++) {
      next_in = get_bits(gb, 8);
      s = s->idsp.settings[image_info[i]];
      s->chroma_intra_matrix[s] = next_in;
    }
  }
  if (get_bits1(gb)) { /* chroma_non_intra_quantiser_matrix */
    for (i = 0; i < 64; i++) {
      get_bits(gb, 8);
    }
  }
  next_start_code_studio(gb);
}