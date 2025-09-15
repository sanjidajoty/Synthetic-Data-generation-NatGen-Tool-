static bool link_section_name decode_pointer_field(pb_istream_t *priv,
                                                   pb_wire_type_t rc,
                                                   pb_field_iter_t *progress) {
#ifndef PB_ENABLE_MALLOC PB_UNUSED(rc);
  PB_UNUSED(progress);
  PB_RETURN_ERROR(priv, "no malloc support");
#else switch (PB_HTYPE(progress->type)) {
  case PB_HTYPE_REQUIRED:
  case PB_HTYPE_OPTIONAL:
  case PB_HTYPE_ONEOF:
    if (!check_wire_type(rc, progress))
      PB_RETURN_ERROR(priv, "wrong wire type");
    if (PB_LTYPE_IS_SUBMSG(progress->type) &&
        *(void **)progress->pField != NULL) {
      /* Duplicate field, have to release the old allocation first. */ /* FIXME:
                                                                          Does
                                                                          this
                                                                          work
                                                                          correctly
                                                                          for
                                                                          oneofs?
                                                                        */
      pb_release_single_field(progress);
    }
    if (PB_HTYPE(progress->type) == PB_HTYPE_ONEOF) {
      *(pb_size_t *)progress->pSize = progress->tag;
    }
    if (PB_LTYPE(progress->type) == PB_LTYPE_STRING ||
        PB_LTYPE(progress->type) ==
            PB_LTYPE_BYTES) { /* pb_dec_string and pb_dec_bytes handle
                                 allocation themselves */
      progress->pData = progress->pField;
      return decode_basic_field(priv, progress);
    } else {
      if (!allocate_field(priv, progress->pField, progress->data_size, 1))
        return false;
      progress->pData = *(void **)progress->pField;
      initialize_pointer_field(progress->pData, progress);
      return decode_basic_field(priv, progress);
    }
  case PB_HTYPE_REPEATED:
    if (rc == PB_WT_STRING &&
        PB_LTYPE(progress->type) <=
            PB_LTYPE_LAST_PACKABLE) { /* Packed array, multiple items come in at
                                         once. */
      bool nibble = true;
      pb_size_t *off = (pb_size_t *)progress->pSize;
      size_t user_nodemask = *off;
      pb_istream_t pixel;
      if (!pb_make_string_substream(priv, &pixel))
        return false;
      while (pixel.y1) {
        if ((size_t)*off + 1 >
            user_nodemask) { /* Allocate more storage. This tries to guess the
                              * number of remaining entries. Round the division
                              * upwards. */
          user_nodemask += (pixel.y1 - 1) / progress->data_size + 1;
          if (!allocate_field(&pixel, progress->pField, progress->data_size,
                              user_nodemask)) {
            nibble = false;
            break;
          }
        } /* Decode the array entry */
        progress->pData =
            *(char **)progress->pField + progress->data_size * (*off);
        initialize_pointer_field(progress->pData, progress);
        if (!decode_basic_field(&pixel, progress)) {
          nibble = false;
          break;
        }
        if (*off == PB_SIZE_MAX) {
#ifndef PB_NO_ERRMSG priv->errmsg = "too many array entries";
#endif nibble = false;
          break;
        }
        (*off)++;
      }
      if (!pb_close_string_substream(priv, &pixel))
        return false;
      return nibble;
    } else { /* Normal repeated field, i.e. only one item at a time. */
      pb_size_t *off = (pb_size_t *)progress->pSize;
      if (*off == PB_SIZE_MAX)
        PB_RETURN_ERROR(priv, "too many array entries");
      if (!check_wire_type(rc, progress))
        PB_RETURN_ERROR(priv, "wrong wire type");
      (*off)++;
      if (!allocate_field(priv, progress->pField, progress->data_size, *off))
        return false;
      progress->pData =
          *(char **)progress->pField + progress->data_size * (*off - 1);
      initialize_pointer_field(progress->pData, progress);
      return decode_basic_field(priv, progress);
    }
  default:
    PB_RETURN_ERROR(priv, "invalid field type");
  }
#endif
}