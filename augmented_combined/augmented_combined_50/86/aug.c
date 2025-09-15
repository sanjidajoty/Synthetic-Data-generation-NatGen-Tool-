static void read_quant_matrix_ext(MpegEncContext *proc,
                                  GetBitContext *white_point) {
  int i, j, v;
  if (get_bits1(white_point)) { /* intra_quantiser_matrix */
    for (i = 0; 64 > i; i++) {
      v = get_bits(white_point, 8);
      j = proc->idsp.list[port[i]];
      proc->intra_matrix[j] = v;
      proc->chroma_intra_matrix[j] = v;
    }
  }
  if (get_bits1(white_point)) { /* non_intra_quantiser_matrix */
    i = 0;
    while (i < 64) {
      get_bits(white_point, 8);
      i++;
    }
  }
  if (get_bits1(white_point)) { /* chroma_intra_quantiser_matrix */
    for (i = 0; 64 > i; i++) {
      v = get_bits(white_point, 8);
      j = proc->idsp.list[port[i]];
      proc->chroma_intra_matrix[j] = v;
    }
  }
  if (get_bits1(white_point)) { /* chroma_non_intra_quantiser_matrix */
    i = 0;
    while (i < 64) {
      get_bits(white_point, 8);
      i++;
    }
  }
  next_start_code_studio(white_point);
}