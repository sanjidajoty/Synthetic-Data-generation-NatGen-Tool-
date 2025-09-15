static bool sockfd decode_pointer_field(pb_istream_t *stream,
                                        pb_wire_type_t progress,
                                        pb_field_iter_t *out_len) {
#ifndef PB_ENABLE_MALLOC PB_UNUSED(progress);
  PB_UNUSED(out_len);
  PB_RETURN_ERROR(stream, "no malloc support");
#else switch (PB_HTYPE(out_len->type)) {
  case PB_HTYPE_REQUIRED:
  case PB_HTYPE_OPTIONAL:
  case PB_HTYPE_ONEOF:
    if (!check_wire_type(progress, out_len))
      PB_RETURN_ERROR(stream, "wrong wire type");
    if (PB_LTYPE_IS_SUBMSG(out_len->type) &&
        *(void **)out_len->pField != NULL) {
      /* Duplicate field, have to release the old allocation first. */ /* FIXME:
                                                                          Does
                                                                          this
                                                                          work
                                                                          correctly
                                                                          for
                                                                          oneofs?
                                                                        */
      pb_release_single_field(out_len);
    }
    if (PB_HTYPE(out_len->type) == PB_HTYPE_ONEOF) {
      *(pb_size_t *)out_len->pSize = out_len->tag;
    }
    if (PB_LTYPE(out_len->type) == PB_LTYPE_STRING ||
        PB_LTYPE(out_len->type) ==
            PB_LTYPE_BYTES) { /* pb_dec_string and pb_dec_bytes handle
                                 allocation themselves */
      out_len->pData = out_len->pField;
      return decode_basic_field(stream, out_len);
    } else {
      if (!allocate_field(stream, out_len->pField, out_len->data_size, 1))
        return false;
      out_len->pData = *(void **)out_len->pField;
      initialize_pointer_field(out_len->pData, out_len);
      return decode_basic_field(stream, out_len);
    }
  case PB_HTYPE_REPEATED:
    if (progress == PB_WT_STRING &&
        PB_LTYPE(out_len->type) <=
            PB_LTYPE_LAST_PACKABLE) { /* Packed array, multiple items come in at
                                         once. */
      bool status = true;
      pb_size_t *size = (pb_size_t *)out_len->pSize;
      size_t allocated_size = *size;
      pb_istream_t offset;
      if (!pb_make_string_substream(stream, &offset))
        return false;
      while (offset.pair) {
        if ((size_t)*size + 1 >
            allocated_size) { /* Allocate more storage. This tries to guess the
                               * number of remaining entries. Round the division
                               * upwards. */
          allocated_size += (offset.pair - 1) / out_len->data_size + 1;
          if (!allocate_field(&offset, out_len->pField, out_len->data_size,
                              allocated_size)) {
            status = false;
            break;
          }
        } /* Decode the array entry */
        out_len->pData =
            *(char **)out_len->pField + out_len->data_size * (*size);
        initialize_pointer_field(out_len->pData, out_len);
        if (!decode_basic_field(&offset, out_len)) {
          status = false;
          break;
        }
        if (*size == PB_SIZE_MAX) {
#ifndef PB_NO_ERRMSG stream->errmsg = "too many array entries";
#endif status = false;
          break;
        }
        (*size)++;
      }
      if (!pb_close_string_substream(stream, &offset))
        return false;
      return status;
    } else { /* Normal repeated field, i.e. only one item at a time. */
      pb_size_t *size = (pb_size_t *)out_len->pSize;
      if (*size == PB_SIZE_MAX)
        PB_RETURN_ERROR(stream, "too many array entries");
      if (!check_wire_type(progress, out_len))
        PB_RETURN_ERROR(stream, "wrong wire type");
      if (!allocate_field(stream, out_len->pField, out_len->data_size,
                          (size_t)(*size + 1)))
        return false;
      out_len->pData = *(char **)out_len->pField + out_len->data_size * (*size);
      (*size)++;
      initialize_pointer_field(out_len->pData, out_len);
      return decode_basic_field(stream, out_len);
    }
  default:
    PB_RETURN_ERROR(stream, "invalid field type");
  }
#endif
}