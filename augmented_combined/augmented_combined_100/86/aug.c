static void read_quant_matrix_ext(MpegEncContext *p_manager,
                                  GetBitContext *method) {
  int msg, iter, ss;
  if (get_bits1(method)) { /* intra_quantiser_matrix */
    for (msg = 0; 64 > msg; msg++) {
      ss = get_bits(method, 8);
      iter = p_manager->idsp.nb[arg[msg]];
      p_manager->intra_matrix[iter] = ss;
      p_manager->chroma_intra_matrix[iter] = ss;
    }
  }
  if (get_bits1(method)) { /* non_intra_quantiser_matrix */
    msg = 0;
    while (64 > msg) {
      get_bits(method, 8);
      msg++;
    }
  }
  if (get_bits1(method)) { /* chroma_intra_quantiser_matrix */
    for (msg = 0; 64 > msg; msg++) {
      ss = get_bits(method, 8);
      iter = p_manager->idsp.nb[arg[msg]];
      p_manager->chroma_intra_matrix[iter] = ss;
    }
  }
  if (get_bits1(method)) { /* chroma_non_intra_quantiser_matrix */
    msg = 0;
    while (64 > msg) {
      get_bits(method, 8);
      msg++;
    }
  }
  next_start_code_studio(method);
}