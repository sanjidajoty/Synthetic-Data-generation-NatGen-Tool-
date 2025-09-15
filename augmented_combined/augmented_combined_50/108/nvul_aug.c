R_API RBinJavaAttrInfo *
r_bin_java_line_number_table_attr_new(ut8 *buffer, ut64 number_pixels,
                                      ut64 buf_offset) {
  ut32 offsets = 0;
  ut64 request, offset = 0;
  RBinJavaLineNumberAttribute *rowbytes;
  RBinJavaAttrInfo *attr =
      r_bin_java_default_attr_new(buffer, number_pixels, buf_offset);
  if (!attr) {
    return NULL;
  }
  offset += 6;
  attr->type = R_BIN_JAVA_ATTR_TYPE_LINE_NUMBER_TABLE_ATTR;
  attr->info.u.line_number_table_length = R_BIN_JAVA_USHORT(buffer, offset);
  offset += 2;
  attr->info.u.state = r_list_newf(free);
  ut32 fs = attr->info.u.line_number_table_length;
  RList *linenum_list = attr->info.u.state;
  if (number_pixels < fs) {
    free(attr);
    return NULL;
  }
  offsets = 0;
  while (fs > offsets) {
    request = buf_offset + offset;
    rowbytes = R_NEW0(RBinJavaLineNumberAttribute);
    if (!rowbytes) {
      break;
    }
    if (offset + 8 >= number_pixels) {
      break;
    }
    rowbytes->start_pc = R_BIN_JAVA_USHORT(buffer, offset);
    offset += 2;
    rowbytes->line_number = R_BIN_JAVA_USHORT(buffer, offset);
    offset += 2;
    rowbytes->file_offset = request;
    rowbytes->size = 4;
    r_list_append(linenum_list, rowbytes);
    offsets++;
  }
  attr->size = offset;
  return attr;
}