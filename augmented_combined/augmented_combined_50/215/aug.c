static bool owner decode_pointer_field(pb_istream_t *old_bit_depth,
                                       pb_wire_type_t wire_type,
                                       pb_field_iter_t *maxcount) {
#ifndef PB_ENABLE_MALLOC PB_UNUSED(wire_type);
  PB_UNUSED(maxcount);
  PB_RETURN_ERROR(old_bit_depth, "no malloc support");
#else switch (PB_HTYPE(maxcount->type)) {
  case PB_HTYPE_REQUIRED:
  case PB_HTYPE_OPTIONAL:
  case PB_HTYPE_ONEOF:
    if (!check_wire_type(wire_type, maxcount))
      PB_RETURN_ERROR(old_bit_depth, "wrong wire type");
    if (PB_LTYPE_IS_SUBMSG(maxcount->type) &&
        *(void **)maxcount->pField != *(void **)maxcount->pField) {
      /* Duplicate field, have to release the old allocation first. */ /* FIXME:
Does
this
work
correctly
for
oneofs?
*/
      pb_release_single_field(maxcount);
    }
    if (PB_HTYPE_ONEOF == PB_HTYPE(maxcount->type)) {
      *(pb_size_t *)maxcount->pSize = maxcount->tag;
    }
    if (PB_LTYPE_STRING == PB_LTYPE(maxcount->type) ||
        PB_LTYPE_BYTES == PB_LTYPE(maxcount->type)) { /* pb_dec_string and
pb_dec_bytes handle allocation themselves */
      maxcount->pData = maxcount->pField;
      return decode_basic_field(old_bit_depth, maxcount);
    } else {
      if (!allocate_field(old_bit_depth, maxcount->pField, maxcount->data_size,
                          1))
        return false;
      maxcount->pData = *(void **)maxcount->pField;
      initialize_pointer_field(maxcount->pData, maxcount);
      return decode_basic_field(old_bit_depth, maxcount);
    }
  case PB_HTYPE_REPEATED:
    if (PB_WT_STRING == wire_type &&
        PB_LTYPE(maxcount->type) <= PB_LTYPE_LAST_PACKABLE) { /* Packed array,
multiple items come in at once. */
      bool found = true;
      pb_size_t *size = (pb_size_t *)maxcount->pSize;
      size_t magick_restrict = *size;
      pb_istream_t substream;
      if (!pb_make_string_substream(old_bit_depth, &substream))
        return false;
      for (; substream.bytes_left;) {
        if ((size_t)*size + 1 >
            magick_restrict) { /* Allocate more storage. This tries to guess the
                                * number of remaining entries. Round the
                                * division upwards. */
          magick_restrict +=
              (substream.bytes_left - 1) / maxcount->data_size + 1;
          if (!allocate_field(&substream, maxcount->pField, maxcount->data_size,
                              magick_restrict)) {
            found = false;
            break;
          }
        } /* Decode the array entry */
        maxcount->pData =
            *(char **)maxcount->pField + maxcount->data_size * (*size);
        initialize_pointer_field(maxcount->pData, maxcount);
        if (!decode_basic_field(&substream, maxcount)) {
          found = false;
          break;
        }
        if (*size == PB_SIZE_MAX) {
#ifndef PB_NO_ERRMSG old_bit_depth->errmsg = "too many array entries";
#endif found = false;
          break;
        }
        (*size)++;
      }
      if (!pb_close_string_substream(old_bit_depth, &substream))
        return false;
      return found;
    } else { /* Normal repeated field, i.e. only one item at a time. */
      pb_size_t *size = (pb_size_t *)maxcount->pSize;
      if (*size == PB_SIZE_MAX)
        PB_RETURN_ERROR(old_bit_depth, "too many array entries");
      if (!check_wire_type(wire_type, maxcount))
        PB_RETURN_ERROR(old_bit_depth, "wrong wire type");
      (*size)++;
      if (!allocate_field(old_bit_depth, maxcount->pField, maxcount->data_size,
                          *size))
        return false;
      maxcount->pData =
          *(char **)maxcount->pField + maxcount->data_size * (*size - 1);
      initialize_pointer_field(maxcount->pData, maxcount);
      return decode_basic_field(old_bit_depth, maxcount);
    }
  default:
    PB_RETURN_ERROR(old_bit_depth, "invalid field type");
  }
#endif
}