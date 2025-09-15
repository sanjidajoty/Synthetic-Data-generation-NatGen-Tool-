static int decode_studio_vop_header(Mpeg4DecContext *r,
                                    GetBitContext *iov_base) {
  MpegEncContext *s = &r->m;
  if (get_bits_left(iov_base) <= 32)
    return 0;
  s->partitioned_frame = 0;
  s->decode_mb = mpeg4_decode_studio_mb;
  decode_smpte_tc(r, iov_base);
  skip_bits(iov_base, 10); /* temporal_reference */
  skip_bits(iov_base, 2);  /* vop_structure */
  s->pict_type =
      get_bits(iov_base, 2) + AV_PICTURE_TYPE_I;    /* vop_coding_type */
  if (get_bits1(iov_base)) {                        /* vop_coded */
    skip_bits1(iov_base);                           /* top_field_first */
    skip_bits1(iov_base);                           /* repeat_first_field */
    s->progressive_frame = get_bits1(iov_base) ^ 1; /* progressive_frame */
  }
  if (s->pict_type == AV_PICTURE_TYPE_I) {
    if (get_bits1(iov_base))
      reset_studio_dc_predictors(s);
  }
  if (r->shape != BIN_ONLY_SHAPE) {
    s->alternate_scan = get_bits1(iov_base);
    s->frame_pred_frame_dct = get_bits1(iov_base);
    s->dct_precision = get_bits(iov_base, 2);
    s->intra_dc_precision = get_bits(iov_base, 2);
    s->q_scale_type = get_bits1(iov_base);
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
  next_start_code_studio(iov_base);
  extension_and_user_data(s, iov_base, 4);
  return 0;
}