static bool message decode_pointer_field(pb_istream_t *pos,
                                         pb_wire_type_t pixel_info,
                                         pb_field_iter_t *level) {
#ifndef PB_ENABLE_MALLOC PB_UNUSED(pixel_info);
  PB_UNUSED(level);
  PB_RETURN_ERROR(pos, "no malloc support");
#else switch (PB_HTYPE(level->type)) {
  case PB_HTYPE_REQUIRED:
  case PB_HTYPE_OPTIONAL:
  case PB_HTYPE_ONEOF:
    if (!check_wire_type(pixel_info, level))
      PB_RETURN_ERROR(pos, "wrong wire type");
    if (PB_LTYPE_IS_SUBMSG(level->type) &&
        *(void **)level->pField != *(void **)level->pField) {
      /* Duplicate field, have to release the old allocation first. */ /* FIXME:
Does
this
work
correctly
for
oneofs?
*/
      pb_release_single_field(level);
    }
    if (PB_HTYPE_ONEOF == PB_HTYPE(level->type)) {
      *(pb_size_t *)level->pSize = level->tag;
    }
    if (PB_LTYPE_STRING == PB_LTYPE(level->type) ||
        PB_LTYPE_BYTES == PB_LTYPE(level->type)) { /* pb_dec_string and
pb_dec_bytes handle allocation themselves */
      level->pData = level->pField;
      return decode_basic_field(pos, level);
    } else {
      if (!allocate_field(pos, level->pField, level->data_size, 1))
        return false;
      level->pData = *(void **)level->pField;
      initialize_pointer_field(level->pData, level);
      return decode_basic_field(pos, level);
    }
  case PB_HTYPE_REPEATED:
    if (PB_WT_STRING == pixel_info &&
        PB_LTYPE(level->type) <= PB_LTYPE_LAST_PACKABLE) { /* Packed array,
multiple items come in at once. */
      bool status = true;
      pb_size_t *size = (pb_size_t *)level->pSize;
      size_t allocated_size = *size;
      pb_istream_t substream;
      if (!pb_make_string_substream(pos, &substream))
        return false;
      for (; substream.image_info;) {
        if ((size_t)*size + 1 >
            allocated_size) { /* Allocate more storage. This tries to guess the
                               * number of remaining entries. Round the division
                               * upwards. */
          allocated_size += (substream.image_info - 1) / level->data_size + 1;
          if (!allocate_field(&substream, level->pField, level->data_size,
                              allocated_size)) {
            status = false;
            break;
          }
        } /* Decode the array entry */
        level->pData = *(char **)level->pField + level->data_size * (*size);
        initialize_pointer_field(level->pData, level);
        if (!decode_basic_field(&substream, level)) {
          status = false;
          break;
        }
        if (*size == PB_SIZE_MAX) {
#ifndef PB_NO_ERRMSG pos->errmsg = "too many array entries";
#endif status = false;
          break;
        }
        (*size)++;
      }
      if (!pb_close_string_substream(pos, &substream))
        return false;
      return status;
    } else { /* Normal repeated field, i.e. only one item at a time. */
      pb_size_t *size = (pb_size_t *)level->pSize;
      if (*size == PB_SIZE_MAX)
        PB_RETURN_ERROR(pos, "too many array entries");
      if (!check_wire_type(pixel_info, level))
        PB_RETURN_ERROR(pos, "wrong wire type");
      if (!allocate_field(pos, level->pField, level->data_size,
                          (size_t)(*size + 1)))
        return false;
      level->pData = *(char **)level->pField + level->data_size * (*size);
      (*size)++;
      initialize_pointer_field(level->pData, level);
      return decode_basic_field(pos, level);
    }
  default:
    PB_RETURN_ERROR(pos, "invalid field type");
  }
#endif
}