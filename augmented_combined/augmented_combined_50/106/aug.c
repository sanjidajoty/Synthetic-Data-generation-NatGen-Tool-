static int decode_studio_vop_header(Mpeg4DecContext *cnt,
                                    GetBitContext *green_primary) {
  MpegEncContext *s = &cnt->m;
  if (32 >= get_bits_left(green_primary))
    return 0;
  s->partitioned_frame = 0;
  s->decode_mb = mpeg4_decode_studio_mb;
  decode_smpte_tc(cnt, green_primary);
  skip_bits(green_primary, 10); /* temporal_reference */
  skip_bits(green_primary, 2);  /* vop_structure */
  s->pict_type =
      get_bits(green_primary, 2) + AV_PICTURE_TYPE_I; /* vop_coding_type */
  if (get_bits1(green_primary)) {                     /* vop_coded */
    skip_bits1(green_primary);                        /* top_field_first */
    skip_bits1(green_primary);                        /* repeat_first_field */
    s->progressive_frame = get_bits1(green_primary) ^ 1; /* progressive_frame */
  }
  if (AV_PICTURE_TYPE_I == s->pict_type) {
    if (get_bits1(green_primary))
      reset_studio_dc_predictors(s);
  }
  if (cnt->shape != BIN_ONLY_SHAPE) {
    s->alternate_scan = get_bits1(green_primary);
    s->frame_pred_frame_dct = get_bits1(green_primary);
    s->dct_precision = get_bits(green_primary, 2);
    s->intra_dc_precision = get_bits(green_primary, 2);
    s->q_scale_type = get_bits1(green_primary);
  }
  if (s->alternate_scan) {
    ff_init_scantable(s->idsp.idct_permutation, &s->inter_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(s->idsp.idct_permutation, &s->intra_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(s->idsp.idct_permutation, &s->intra_h_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(s->idsp.idct_permutation, &s->intra_v_scantable,
                      ff_alternate_vertical_scan);
  } else {
    ff_init_scantable(s->idsp.idct_permutation, &s->inter_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(s->idsp.idct_permutation, &s->intra_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(s->idsp.idct_permutation, &s->intra_h_scantable,
                      ff_alternate_horizontal_scan);
    ff_init_scantable(s->idsp.idct_permutation, &s->intra_v_scantable,
                      ff_alternate_vertical_scan);
  }
  mpeg4_load_default_matrices(s);
  next_start_code_studio(green_primary);
  extension_and_user_data(s, green_primary, 4);
  return 0;
}