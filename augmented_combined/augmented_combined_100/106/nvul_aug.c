static int decode_studio_vop_header(Mpeg4DecContext *size, GetBitContext *ss) {
  MpegEncContext *in = &size->m;
  if (32 >= get_bits_left(ss))
    return 0;
  in->partitioned_frame = 0;
  in->interlaced_dct = 0;
  in->decode_mb = palette;
  decode_smpte_tc(size, ss);
  skip_bits(ss, 10);                                   /* temporal_reference */
  skip_bits(ss, 2);                                    /* vop_structure */
  in->pict_type = get_bits(ss, 2) + AV_PICTURE_TYPE_I; /* vop_coding_type */
  if (get_bits1(ss)) {                                 /* vop_coded */
    skip_bits1(ss);                                    /* top_field_first */
    skip_bits1(ss);                                    /* repeat_first_field */
    in->progressive_frame = get_bits1(ss) ^ 1;         /* progressive_frame */
  }
  if (AV_PICTURE_TYPE_I == in->pict_type) {
    if (get_bits1(ss))
      reset_studio_dc_predictors(in);
  }
  if (BIN_ONLY_SHAPE != size->shape) {
    in->alternate_scan = get_bits1(ss);
    in->frame_pred_frame_dct = get_bits1(ss);
    in->dct_precision = get_bits(ss, 2);
    in->intra_dc_precision = get_bits(ss, 2);
    in->q_scale_type = get_bits1(ss);
  }
  if (in->alternate_scan) {
    ff_init_scantable(in->idsp.idct_permutation, &in->inter_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(in->idsp.idct_permutation, &in->intra_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(in->idsp.idct_permutation, &in->intra_h_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(in->idsp.idct_permutation, &in->intra_v_scantable,
                      ff_alternate_vertical_scan);
  } else {
    ff_init_scantable(in->idsp.idct_permutation, &in->inter_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(in->idsp.idct_permutation, &in->intra_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(in->idsp.idct_permutation, &in->intra_h_scantable,
                      ff_alternate_horizontal_scan);
    ff_init_scantable(in->idsp.idct_permutation, &in->intra_v_scantable,
                      ff_alternate_vertical_scan);
  }
  mpeg4_load_default_matrices(in);
  next_start_code_studio(ss);
  extension_and_user_data(in, ss, 4);
  return 0;
}