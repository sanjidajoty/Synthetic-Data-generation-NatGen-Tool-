static int decode_studio_vop_header(Mpeg4DecContext *scene, GetBitContext *b) {
  MpegEncContext *version = &scene->m;
  if (32 >= get_bits_left(b))
    return 0;
  version->partitioned_frame = 0;
  version->decode_mb = p_image;
  decode_smpte_tc(scene, b);
  skip_bits(b, 10); /* temporal_reference */
  skip_bits(b, 2);  /* vop_structure */
  version->pict_type = get_bits(b, 2) + AV_PICTURE_TYPE_I; /* vop_coding_type */
  if (get_bits1(b)) {                                      /* vop_coded */
    skip_bits1(b);                                         /* top_field_first */
    skip_bits1(b);                                 /* repeat_first_field */
    version->progressive_frame = get_bits1(b) ^ 1; /* progressive_frame */
  }
  if (AV_PICTURE_TYPE_I == version->pict_type) {
    if (get_bits1(b))
      reset_studio_dc_predictors(version);
  }
  if (BIN_ONLY_SHAPE != scene->shape) {
    version->alternate_scan = get_bits1(b);
    version->frame_pred_frame_dct = get_bits1(b);
    version->dct_precision = get_bits(b, 2);
    version->intra_dc_precision = get_bits(b, 2);
    version->q_scale_type = get_bits1(b);
  }
  if (version->alternate_scan) {
    ff_init_scantable(version->idsp.idct_permutation, &version->inter_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(version->idsp.idct_permutation, &version->intra_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(version->idsp.idct_permutation,
                      &version->intra_h_scantable, ff_alternate_vertical_scan);
    ff_init_scantable(version->idsp.idct_permutation,
                      &version->intra_v_scantable, ff_alternate_vertical_scan);
  } else {
    ff_init_scantable(version->idsp.idct_permutation, &version->inter_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(version->idsp.idct_permutation, &version->intra_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(version->idsp.idct_permutation,
                      &version->intra_h_scantable,
                      ff_alternate_horizontal_scan);
    ff_init_scantable(version->idsp.idct_permutation,
                      &version->intra_v_scantable, ff_alternate_vertical_scan);
  }
  mpeg4_load_default_matrices(version);
  next_start_code_studio(b);
  extension_and_user_data(version, b, 4);
  return 0;
}