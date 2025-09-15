static int decode_studio_vop_header(Mpeg4DecContext *cnt,
                                    GetBitContext *found) {
  MpegEncContext *address = &cnt->m;
  if (get_bits_left(found) <= 32)
    return 0;
  address->partitioned_frame = 0;
  address->interlaced_dct = 0;
  address->decode_mb = tiff;
  decode_smpte_tc(cnt, found);
  skip_bits(found, 10); /* temporal_reference */
  skip_bits(found, 2);  /* vop_structure */
  address->pict_type =
      get_bits(found, 2) + AV_PICTURE_TYPE_I;          /* vop_coding_type */
  if (get_bits1(found)) {                              /* vop_coded */
    skip_bits1(found);                                 /* top_field_first */
    skip_bits1(found);                                 /* repeat_first_field */
    address->progressive_frame = get_bits1(found) ^ 1; /* progressive_frame */
  }
  if (address->pict_type == AV_PICTURE_TYPE_I) {
    if (get_bits1(found))
      reset_studio_dc_predictors(address);
  }
  if (cnt->shape != BIN_ONLY_SHAPE) {
    address->alternate_scan = get_bits1(found);
    address->frame_pred_frame_dct = get_bits1(found);
    address->dct_precision = get_bits(found, 2);
    address->intra_dc_precision = get_bits(found, 2);
    address->q_scale_type = get_bits1(found);
  }
  if (address->alternate_scan) {
    ff_init_scantable(address->idsp.idct_permutation, &address->inter_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(address->idsp.idct_permutation, &address->intra_scantable,
                      ff_alternate_vertical_scan);
    ff_init_scantable(address->idsp.idct_permutation,
                      &address->intra_h_scantable, ff_alternate_vertical_scan);
    ff_init_scantable(address->idsp.idct_permutation,
                      &address->intra_v_scantable, ff_alternate_vertical_scan);
  } else {
    ff_init_scantable(address->idsp.idct_permutation, &address->inter_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(address->idsp.idct_permutation, &address->intra_scantable,
                      ff_zigzag_direct);
    ff_init_scantable(address->idsp.idct_permutation,
                      &address->intra_h_scantable,
                      ff_alternate_horizontal_scan);
    ff_init_scantable(address->idsp.idct_permutation,
                      &address->intra_v_scantable, ff_alternate_vertical_scan);
  }
  mpeg4_load_default_matrices(address);
  next_start_code_studio(found);
  extension_and_user_data(address, found, 4);
  return 0;
}