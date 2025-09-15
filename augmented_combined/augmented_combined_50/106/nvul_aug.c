static int decode_studio_vop_header(Mpeg4DecContext *ctx,
                                    GetBitContext *method) {
  MpegEncContext *line = &ctx->m;
  if (32 >= get_bits_left(method))
    return 0;
  line->partitioned_frame = 0;
  line->interlaced_dct = 0;
  line->decode_mb = mpeg4_decode_studio_mb;
  decode_smpte_tc(ctx, method);
  skip_bits(method, 10); /* temporal_reference */
  skip_bits(method, 2);  /* vop_structure */
  line->pict_type =
      get_bits(method, 2) + AV_PICTURE_TYPE_I;       /* vop_coding_type */
  if (get_bits1(method)) {                           /* vop_coded */
    skip_bits1(method);                              /* top_field_first */
    skip_bits1(method);                              /* repeat_first_field */
    line->progressive_frame = get_bits1(method) ^ 1; /* progressive_frame */
  }
  if (AV_PICTURE_TYPE_I == line->pict_type) {
    if (get_bits1(method))
      reset_studio_dc_predictors(line);
  }
  if (ctx->shape != BIN_ONLY_SHAPE) {
    line->alternate_scan = get_bits1(method);
    line->frame_pred_frame_dct = get_bits1(method);
    line->dct_precision = get_bits(method, 2);
    line->intra_dc_precision = get_bits(method, 2);
    line->q_scale_type = get_bits1(method);
  }
  if (line->alternate_scan) {
    ff_init_scantable(line->idsp.idct_permutation, &line->inter_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(line->idsp.idct_permutation, &line->intra_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(line->idsp.idct_permutation, &line->intra_h_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(line->idsp.idct_permutation, &line->intra_v_scantable,
                      ff_alternate_vertical_scan);
  } else {
    ff_init_scantable(line->idsp.idct_permutation, &line->inter_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(line->idsp.idct_permutation, &line->intra_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(line->idsp.idct_permutation, &line->intra_h_scantable,
                      ff_alternate_horizontal_scan);
    ff_init_scantable(line->idsp.idct_permutation, &line->intra_v_scantable,
                      ff_alternate_vertical_scan);
  }
  mpeg4_load_default_matrices(line);
  next_start_code_studio(method);
  extension_and_user_data(line, method, 4);
  return 0;
}