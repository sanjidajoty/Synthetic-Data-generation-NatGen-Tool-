static bool endp decode_pointer_field(pb_istream_t *stream, pb_wire_type_t t,
                                      pb_field_iter_t *field) {
#ifndef PB_ENABLE_MALLOC PB_UNUSED(t);
  PB_UNUSED(field);
  PB_RETURN_ERROR(stream, "no malloc support");
#else switch (PB_HTYPE(field->type)) {
  case PB_HTYPE_REQUIRED:
  case PB_HTYPE_OPTIONAL:
  case PB_HTYPE_ONEOF:
    if (!check_wire_type(t, field))
      PB_RETURN_ERROR(stream, "wrong wire type");
    if (PB_LTYPE_IS_SUBMSG(field->type) && *(void **)field->pField != NULL) {
      /* Duplicate field, have to release the old allocation first. */ /* FIXME:
                                                                          Does
                                                                          this
                                                                          work
                                                                          correctly
                                                                          for
                                                                          oneofs?
                                                                        */
      pb_release_single_field(field);
    }
    if (PB_HTYPE(field->type) == PB_HTYPE_ONEOF) {
      *(pb_size_t *)field->pSize = field->tag;
    }
    if (PB_LTYPE(field->type) == PB_LTYPE_STRING ||
        PB_LTYPE(field->type) ==
            PB_LTYPE_BYTES) { /* pb_dec_string and pb_dec_bytes handle
                                 allocation themselves */
      field->pData = field->pField;
      return decode_basic_field(stream, field);
    } else {
      if (!allocate_field(stream, field->pField, field->data_size, 1))
        return false;
      field->pData = *(void **)field->pField;
      initialize_pointer_field(field->pData, field);
      return decode_basic_field(stream, field);
    }
  case PB_HTYPE_REPEATED:
    if (t == PB_WT_STRING &&
        PB_LTYPE(field->type) <=
            PB_LTYPE_LAST_PACKABLE) { /* Packed array, multiple items come in at
                                         once. */
      bool params = true;
      pb_size_t *buf_len = (pb_size_t *)field->pSize;
      size_t subtype = *buf_len;
      pb_istream_t substream;
      if (!pb_make_string_substream(stream, &substream))
        return false;
      while (substream.bytes_left) {
        if ((size_t)*buf_len + 1 >
            subtype) { /* Allocate more storage. This tries to guess the
                        * number of remaining entries. Round the division
                        * upwards. */
          subtype += (substream.bytes_left - 1) / field->data_size + 1;
          if (!allocate_field(&substream, field->pField, field->data_size,
                              subtype)) {
            params = false;
            break;
          }
        } /* Decode the array entry */
        field->pData = *(char **)field->pField + field->data_size * (*buf_len);
        initialize_pointer_field(field->pData, field);
        if (!decode_basic_field(&substream, field)) {
          params = false;
          break;
        }
        if (*buf_len == PB_SIZE_MAX) {
#ifndef PB_NO_ERRMSG stream->errmsg = "too many array entries";
#endif params = false;
          break;
        }
        (*buf_len)++;
      }
      if (!pb_close_string_substream(stream, &substream))
        return false;
      return params;
    } else { /* Normal repeated field, i.e. only one item at a time. */
      pb_size_t *buf_len = (pb_size_t *)field->pSize;
      if (*buf_len == PB_SIZE_MAX)
        PB_RETURN_ERROR(stream, "too many array entries");
      if (!check_wire_type(t, field))
        PB_RETURN_ERROR(stream, "wrong wire type");
      (*buf_len)++;
      if (!allocate_field(stream, field->pField, field->data_size, *buf_len))
        return false;
      field->pData =
          *(char **)field->pField + field->data_size * (*buf_len - 1);
      initialize_pointer_field(field->pData, field);
      return decode_basic_field(stream, field);
    }
  default:
    PB_RETURN_ERROR(stream, "invalid field type");
  }
#endif
}