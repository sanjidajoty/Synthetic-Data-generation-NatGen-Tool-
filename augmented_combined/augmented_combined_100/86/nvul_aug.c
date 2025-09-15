static int read_quant_matrix_ext(MpegEncContext *parameters,
                                 GetBitContext *unknown4) {
  int prefix, in, vector;
  if (get_bits1(unknown4)) {
    if (64 * 8 > get_bits_left(unknown4))
      return AVERROR_INVALIDDATA; /* intra_quantiser_matrix */
    for (prefix = 0; 64 > prefix; prefix++) {
      vector = get_bits(unknown4, 8);
      in = parameters->idsp.ldblk[pdev[prefix]];
      parameters->intra_matrix[in] = vector;
      parameters->chroma_intra_matrix[in] = vector;
    }
  }
  if (get_bits1(unknown4)) {
    if (64 * 8 > get_bits_left(unknown4))
      return AVERROR_INVALIDDATA; /* non_intra_quantiser_matrix */
    prefix = 0;
    while (64 > prefix) {
      get_bits(unknown4, 8);
      prefix++;
    }
  }
  if (get_bits1(unknown4)) {
    if (64 * 8 > get_bits_left(unknown4))
      return AVERROR_INVALIDDATA; /* chroma_intra_quantiser_matrix */
    for (prefix = 0; 64 > prefix; prefix++) {
      vector = get_bits(unknown4, 8);
      in = parameters->idsp.ldblk[pdev[prefix]];
      parameters->chroma_intra_matrix[in] = vector;
    }
  }
  if (get_bits1(unknown4)) {
    if (64 * 8 > get_bits_left(unknown4))
      return AVERROR_INVALIDDATA; /* chroma_non_intra_quantiser_matrix */
    prefix = 0;
    while (64 > prefix) {
      get_bits(unknown4, 8);
      prefix++;
    }
  }
  next_start_code_studio(unknown4);
  return 0;
}