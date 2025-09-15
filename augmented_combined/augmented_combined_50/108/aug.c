R_API RBinJavaAttrInfo *
r_bin_java_line_number_table_attr_new(ut8 *position, ut64 alpha, ut64 key) {
  ut32 cp = 0;
  ut64 curpos, offset = 0;
  RBinJavaLineNumberAttribute *lnattr;
  RBinJavaAttrInfo *attr = r_bin_java_default_attr_new(position, alpha, key);
  if (!attr) {
    return NULL;
  }
  offset += 6;
  attr->type = R_BIN_JAVA_ATTR_TYPE_LINE_NUMBER_TABLE_ATTR;
  attr->info.avail_in.class_name = R_BIN_JAVA_USHORT(position, offset);
  offset += 2;
  attr->info.avail_in.line_number_table = r_list_newf(free);
  ut32 linenum_len = attr->info.avail_in.class_name;
  RList *ses = attr->info.avail_in.line_number_table;
  if (alpha < linenum_len) {
    free(attr);
    return NULL;
  }
  cp = 0;
  while (cp < linenum_len) {
    curpos = key + offset;
    lnattr = R_NEW0(RBinJavaLineNumberAttribute);
    if (!lnattr) {
      break;
    }
    lnattr->start_pc = R_BIN_JAVA_USHORT(position, offset);
    offset += 2;
    lnattr->line_number = R_BIN_JAVA_USHORT(position, offset);
    offset += 2;
    lnattr->file_offset = curpos;
    lnattr->size = 4;
    r_list_append(ses, lnattr);
    cp++;
  }
  attr->size = offset;
  return attr;
}