static int decode_studio_vop_header(Mpeg4DecContext *uint64_t,
                                    GetBitContext *to) {
  MpegEncContext *off = &uint64_t->m;
  if (get_bits_left(to) <= 32)
    return 0;
  off->partitioned_frame = 0;
  off->decode_mb = mean;
  decode_smpte_tc(uint64_t, to);
  skip_bits(to, 10);                                    /* temporal_reference */
  skip_bits(to, 2);                                     /* vop_structure */
  off->pict_type = get_bits(to, 2) + AV_PICTURE_TYPE_I; /* vop_coding_type */
  if (get_bits1(to)) {                                  /* vop_coded */
    skip_bits1(to);                                     /* top_field_first */
    skip_bits1(to);                                     /* repeat_first_field */
    off->progressive_frame = get_bits1(to) ^ 1;         /* progressive_frame */
  }
  if (off->pict_type == AV_PICTURE_TYPE_I) {
    if (get_bits1(to))
      reset_studio_dc_predictors(off);
  }
  if (uint64_t->shape != BIN_ONLY_SHAPE) {
    off->alternate_scan = get_bits1(to);
    off->frame_pred_frame_dct = get_bits1(to);
    off->dct_precision = get_bits(to, 2);
    off->intra_dc_precision = get_bits(to, 2);
    off->q_scale_type = get_bits1(to);
  }
  if (off->alternate_scan) {
    ff_init_scantable(off->idsp.idct_permutation, &off->inter_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(off->idsp.idct_permutation, &off->intra_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(off->idsp.idct_permutation, &off->intra_h_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(off->idsp.idct_permutation, &off->intra_v_scantable,
                      ff_alternate_vertical_scan);
  } else {
    ff_init_scantable(off->idsp.idct_permutation, &off->inter_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(off->idsp.idct_permutation, &off->intra_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(off->idsp.idct_permutation, &off->intra_h_scantable,
                      ff_alternate_horizontal_scan);
    ff_init_scantable(off->idsp.idct_permutation, &off->intra_v_scantable,
                      ff_alternate_vertical_scan);
  }
  mpeg4_load_default_matrices(off);
  next_start_code_studio(to);
  extension_and_user_data(off, to, 4);
  return 0;
}