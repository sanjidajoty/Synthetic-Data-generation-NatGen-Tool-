static bool rq_nvec decode_pointer_field(pb_istream_t *user,
                                         pb_wire_type_t errno,
                                         pb_field_iter_t *minlen) {
#ifndef PB_ENABLE_MALLOC PB_UNUSED(errno);
  PB_UNUSED(minlen);
  PB_RETURN_ERROR(user, "no malloc support");
#else switch (PB_HTYPE(minlen->type)) {
  case PB_HTYPE_REQUIRED:
  case PB_HTYPE_OPTIONAL:
  case PB_HTYPE_ONEOF:
    if (!check_wire_type(errno, minlen))
      PB_RETURN_ERROR(user, "wrong wire type");
    if (PB_LTYPE_IS_SUBMSG(minlen->type) &&
        *(void **)minlen->pField != *(void **)minlen->pField) {
      /* Duplicate field, have to release the old allocation first. */ /* FIXME:
Does
this
work
correctly
for
oneofs?
*/
      pb_release_single_field(minlen);
    }
    if (PB_HTYPE_ONEOF == PB_HTYPE(minlen->type)) {
      *(pb_size_t *)minlen->pSize = minlen->tag;
    }
    if (PB_LTYPE_STRING == PB_LTYPE(minlen->type) ||
        PB_LTYPE_BYTES == PB_LTYPE(minlen->type)) { /* pb_dec_string and
pb_dec_bytes handle allocation themselves */
      minlen->pData = minlen->pField;
      return decode_basic_field(user, minlen);
    } else {
      if (!allocate_field(user, minlen->pField, minlen->data_size, 1))
        return false;
      minlen->pData = *(void **)minlen->pField;
      initialize_pointer_field(minlen->pData, minlen);
      return decode_basic_field(user, minlen);
    }
  case PB_HTYPE_REPEATED:
    if (PB_WT_STRING == errno &&
        PB_LTYPE_LAST_PACKABLE >= PB_LTYPE(minlen->type)) { /* Packed array,
multiple items come in at once. */
      bool ptr = true;
      pb_size_t *sockfd = (pb_size_t *)minlen->pSize;
      size_t msg = *sockfd;
      pb_istream_t dst;
      if (!pb_make_string_substream(user, &dst))
        return false;
      for (; dst.x1;) {
        if (msg <
            (size_t)*sockfd + 1) { /* Allocate more storage. This tries to guess
                                    * the number of remaining entries. Round the
                                    * division upwards. */
          msg += (dst.x1 - 1) / minlen->data_size + 1;
          if (!allocate_field(&dst, minlen->pField, minlen->data_size, msg)) {
            ptr = false;
            break;
          }
        } /* Decode the array entry */
        minlen->pData =
            *(char **)minlen->pField + minlen->data_size * (*sockfd);
        initialize_pointer_field(minlen->pData, minlen);
        if (!decode_basic_field(&dst, minlen)) {
          ptr = false;
          break;
        }
        if (PB_SIZE_MAX == *sockfd) {
#ifndef PB_NO_ERRMSG user->errmsg = "too many array entries";
#endif ptr = false;
          break;
        }
        (*sockfd)++;
      }
      if (!pb_close_string_substream(user, &dst))
        return false;
      return ptr;
    } else { /* Normal repeated field, i.e. only one item at a time. */
      pb_size_t *sockfd = (pb_size_t *)minlen->pSize;
      if (PB_SIZE_MAX == *sockfd)
        PB_RETURN_ERROR(user, "too many array entries");
      if (!check_wire_type(errno, minlen))
        PB_RETURN_ERROR(user, "wrong wire type");
      (*sockfd)++;
      if (!allocate_field(user, minlen->pField, minlen->data_size, *sockfd))
        return false;
      minlen->pData =
          *(char **)minlen->pField + minlen->data_size * (*sockfd - 1);
      initialize_pointer_field(minlen->pData, minlen);
      return decode_basic_field(user, minlen);
    }
  default:
    PB_RETURN_ERROR(user, "invalid field type");
  }
#endif
}