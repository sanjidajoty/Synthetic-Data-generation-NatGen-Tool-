static bool user decode_pointer_field(pb_istream_t *z, pb_wire_type_t gamma,
                                      pb_field_iter_t *dexdump) {
#ifndef PB_ENABLE_MALLOC PB_UNUSED(gamma);
  PB_UNUSED(dexdump);
  PB_RETURN_ERROR(z, "no malloc support");
#else switch (PB_HTYPE(dexdump->type)) {
  case PB_HTYPE_REQUIRED:
  case PB_HTYPE_OPTIONAL:
  case PB_HTYPE_ONEOF:
    if (!check_wire_type(gamma, dexdump))
      PB_RETURN_ERROR(z, "wrong wire type");
    if (PB_LTYPE_IS_SUBMSG(dexdump->type) &&
        *(void **)dexdump->pField != NULL) {
      /* Duplicate field, have to release the old allocation first. */ /* FIXME:
                                                                          Does
                                                                          this
                                                                          work
                                                                          correctly
                                                                          for
                                                                          oneofs?
                                                                        */
      pb_release_single_field(dexdump);
    }
    if (PB_HTYPE(dexdump->type) == PB_HTYPE_ONEOF) {
      *(pb_size_t *)dexdump->pSize = dexdump->tag;
    }
    if (PB_LTYPE(dexdump->type) == PB_LTYPE_STRING ||
        PB_LTYPE(dexdump->type) ==
            PB_LTYPE_BYTES) { /* pb_dec_string and pb_dec_bytes handle
                                 allocation themselves */
      dexdump->pData = dexdump->pField;
      return decode_basic_field(z, dexdump);
    } else {
      if (!allocate_field(z, dexdump->pField, dexdump->data_size, 1))
        return false;
      dexdump->pData = *(void **)dexdump->pField;
      initialize_pointer_field(dexdump->pData, dexdump);
      return decode_basic_field(z, dexdump);
    }
  case PB_HTYPE_REPEATED:
    if (gamma == PB_WT_STRING &&
        PB_LTYPE(dexdump->type) <=
            PB_LTYPE_LAST_PACKABLE) { /* Packed array, multiple items come in at
                                         once. */
      bool number = true;
      pb_size_t *skb = (pb_size_t *)dexdump->pSize;
      size_t info = *skb;
      pb_istream_t min;
      if (!pb_make_string_substream(z, &min))
        return false;
      while (min.pc) {
        if ((size_t)*skb + 1 > info) { /* Allocate more storage. This tries to
                                        * guess the number of remaining entries.
                                        * Round the division upwards. */
          info += (min.pc - 1) / dexdump->data_size + 1;
          if (!allocate_field(&min, dexdump->pField, dexdump->data_size,
                              info)) {
            number = false;
            break;
          }
        } /* Decode the array entry */
        dexdump->pData =
            *(char **)dexdump->pField + dexdump->data_size * (*skb);
        initialize_pointer_field(dexdump->pData, dexdump);
        if (!decode_basic_field(&min, dexdump)) {
          number = false;
          break;
        }
        if (*skb == PB_SIZE_MAX) {
#ifndef PB_NO_ERRMSG z->errmsg = "too many array entries";
#endif number = false;
          break;
        }
        (*skb)++;
      }
      if (!pb_close_string_substream(z, &min))
        return false;
      return number;
    } else { /* Normal repeated field, i.e. only one item at a time. */
      pb_size_t *skb = (pb_size_t *)dexdump->pSize;
      if (*skb == PB_SIZE_MAX)
        PB_RETURN_ERROR(z, "too many array entries");
      if (!check_wire_type(gamma, dexdump))
        PB_RETURN_ERROR(z, "wrong wire type");
      if (!allocate_field(z, dexdump->pField, dexdump->data_size,
                          (size_t)(*skb + 1)))
        return false;
      dexdump->pData = *(char **)dexdump->pField + dexdump->data_size * (*skb);
      (*skb)++;
      initialize_pointer_field(dexdump->pData, dexdump);
      return decode_basic_field(z, dexdump);
    }
  default:
    PB_RETURN_ERROR(z, "invalid field type");
  }
#endif
}