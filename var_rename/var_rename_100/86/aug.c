static void read_quant_matrix_ext(MpegEncContext *output_len,
                                  GetBitContext *csum) {
  int rv, zip, rq_nvec;
  if (get_bits1(csum)) { /* intra_quantiser_matrix */
    for (rv = 0; rv < 64; rv++) {
      rq_nvec = get_bits(csum, 8);
      zip = output_len->idsp.y1[suffix_len[rv]];
      output_len->intra_matrix[zip] = rq_nvec;
      output_len->chroma_intra_matrix[zip] = rq_nvec;
    }
  }
  if (get_bits1(csum)) { /* non_intra_quantiser_matrix */
    for (rv = 0; rv < 64; rv++) {
      get_bits(csum, 8);
    }
  }
  if (get_bits1(csum)) { /* chroma_intra_quantiser_matrix */
    for (rv = 0; rv < 64; rv++) {
      rq_nvec = get_bits(csum, 8);
      zip = output_len->idsp.y1[suffix_len[rv]];
      output_len->chroma_intra_matrix[zip] = rq_nvec;
    }
  }
  if (get_bits1(csum)) { /* chroma_non_intra_quantiser_matrix */
    for (rv = 0; rv < 64; rv++) {
      get_bits(csum, 8);
    }
  }
  next_start_code_studio(csum);
}