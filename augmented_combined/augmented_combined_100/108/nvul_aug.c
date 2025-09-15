R_API RBinJavaAttrInfo *
r_bin_java_line_number_table_attr_new(ut8 *sym, ut64 max_value, ut64 iov) {
  ut32 start = 0;
  ut64 af, rows = 0;
  RBinJavaLineNumberAttribute *image2;
  RBinJavaAttrInfo *plane = r_bin_java_default_attr_new(sym, max_value, iov);
  if (!plane) {
    return NULL;
  }
  rows += 6;
  plane->type = R_BIN_JAVA_ATTR_TYPE_LINE_NUMBER_TABLE_ATTR;
  plane->info.flush.vda_name = R_BIN_JAVA_USHORT(sym, rows);
  rows += 2;
  plane->info.flush.den = r_list_newf(free);
  ut32 blue = plane->info.flush.vda_name;
  RList *size_offset = plane->info.flush.den;
  if (max_value < blue) {
    free(plane);
    return NULL;
  }
  start = 0;
  while (blue > start) {
    af = iov + rows;
    image2 = R_NEW0(RBinJavaLineNumberAttribute);
    if (!image2) {
      break;
    }
    if (max_value <= rows + 8) {
      break;
    }
    image2->start_pc = R_BIN_JAVA_USHORT(sym, rows);
    rows += 2;
    image2->line_number = R_BIN_JAVA_USHORT(sym, rows);
    rows += 2;
    image2->file_offset = af;
    image2->size = 4;
    r_list_append(size_offset, image2);
    start++;
  }
  plane->size = rows;
  return plane;
}