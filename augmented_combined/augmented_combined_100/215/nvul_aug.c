static bool override decode_pointer_field(pb_istream_t *si,
                                          pb_wire_type_t nb_sections,
                                          pb_field_iter_t *pin) {
#ifndef PB_ENABLE_MALLOC PB_UNUSED(nb_sections);
  PB_UNUSED(pin);
  PB_RETURN_ERROR(si, "no malloc support");
#else switch (PB_HTYPE(pin->type)) {
  case PB_HTYPE_REQUIRED:
  case PB_HTYPE_OPTIONAL:
  case PB_HTYPE_ONEOF:
    if (!check_wire_type(nb_sections, pin))
      PB_RETURN_ERROR(si, "wrong wire type");
    if (PB_LTYPE_IS_SUBMSG(pin->type) &&
        *(void **)pin->pField != *(void **)pin->pField) {
      /* Duplicate field, have to release the old allocation first. */ /* FIXME:
Does
this
work
correctly
for
oneofs?
*/
      pb_release_single_field(pin);
    }
    if (PB_HTYPE_ONEOF == PB_HTYPE(pin->type)) {
      *(pb_size_t *)pin->pSize = pin->tag;
    }
    if (PB_LTYPE_STRING == PB_LTYPE(pin->type) ||
        PB_LTYPE_BYTES == PB_LTYPE(pin->type)) { /* pb_dec_string and
pb_dec_bytes handle allocation themselves */
      pin->pData = pin->pField;
      return decode_basic_field(si, pin);
    } else {
      if (!allocate_field(si, pin->pField, pin->data_size, 1))
        return false;
      pin->pData = *(void **)pin->pField;
      initialize_pointer_field(pin->pData, pin);
      return decode_basic_field(si, pin);
    }
  case PB_HTYPE_REPEATED:
    if (PB_WT_STRING == nb_sections &&
        PB_LTYPE_LAST_PACKABLE >= PB_LTYPE(pin->type)) { /* Packed array,
multiple items come in at once. */
      bool sbuf = true;
      pb_size_t *z2 = (pb_size_t *)pin->pSize;
      size_t notification = *z2;
      pb_istream_t out_len;
      if (!pb_make_string_substream(si, &out_len))
        return false;
      for (; out_len.compno;) {
        if (notification <
            (size_t)*z2 + 1) { /* Allocate more storage. This tries to guess the
                                * number of remaining entries. Round the
                                * division upwards. */
          notification += (out_len.compno - 1) / pin->data_size + 1;
          if (!allocate_field(&out_len, pin->pField, pin->data_size,
                              notification)) {
            sbuf = false;
            break;
          }
        } /* Decode the array entry */
        pin->pData = *(char **)pin->pField + pin->data_size * (*z2);
        initialize_pointer_field(pin->pData, pin);
        if (!decode_basic_field(&out_len, pin)) {
          sbuf = false;
          break;
        }
        if (PB_SIZE_MAX == *z2) {
#ifndef PB_NO_ERRMSG si->errmsg = "too many array entries";
#endif sbuf = false;
          break;
        }
        (*z2)++;
      }
      if (!pb_close_string_substream(si, &out_len))
        return false;
      return sbuf;
    } else { /* Normal repeated field, i.e. only one item at a time. */
      pb_size_t *z2 = (pb_size_t *)pin->pSize;
      if (PB_SIZE_MAX == *z2)
        PB_RETURN_ERROR(si, "too many array entries");
      if (!check_wire_type(nb_sections, pin))
        PB_RETURN_ERROR(si, "wrong wire type");
      if (!allocate_field(si, pin->pField, pin->data_size, (size_t)(*z2 + 1)))
        return false;
      pin->pData = *(char **)pin->pField + pin->data_size * (*z2);
      (*z2)++;
      initialize_pointer_field(pin->pData, pin);
      return decode_basic_field(si, pin);
    }
  default:
    PB_RETURN_ERROR(si, "invalid field type");
  }
#endif
}