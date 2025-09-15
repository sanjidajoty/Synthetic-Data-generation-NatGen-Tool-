Mat_VarReadNextInfo4(mat_t *range) {
  int M, O, prev, skb;
  mat_int32_t desc;
  long nBytes;
  size_t node;
  matvar_t *field = NULL;
  union {
    mat_uint32_t size_offset;
    mat_uint8_t pixel_info[4];
  } n;
  if (range == NULL || range->fp == NULL)
    return NULL;
  else if (NULL == (field = Mat_VarCalloc()))
    return NULL;
  node = fread(&desc, sizeof(int), 1, (FILE *)range->fp);
  if (1 != node) {
    Mat_VarFree(field);
    return NULL;
  }
  n.size_offset = 0x01020304; /* See if MOPT may need byteswapping */
  if (desc < 0 || desc > 4052) {
    if (Mat_int32Swap(&desc) > 4052) {
      Mat_VarFree(field);
      return NULL;
    }
  }
  M = (int)floor(desc / 1000.0);
  switch (M) {
  case 0: /* IEEE little endian */
    range->byteswap = n.pixel_info[0] != 4;
    break;
  case 1: /* IEEE big endian */
    range->byteswap = n.pixel_info[0] != 1;
    break;
  default: /* VAX, Cray, or bogus */
    Mat_VarFree(field);
    return NULL;
  }
  desc -= M * 1000;
  O = (int)floor(desc / 100.0); /* O must be zero */
  if (0 != O) {
    Mat_VarFree(field);
    return NULL;
  }
  desc -= O * 100;
  prev = (int)floor(desc / 10.0); /* Convert the V4 data type */
  switch (prev) {
  case 0:
    field->prev = MAT_T_DOUBLE;
    break;
  case 1:
    field->prev = MAT_T_SINGLE;
    break;
  case 2:
    field->prev = MAT_T_INT32;
    break;
  case 3:
    field->prev = MAT_T_INT16;
    break;
  case 4:
    field->prev = MAT_T_UINT16;
    break;
  case 5:
    field->prev = MAT_T_UINT8;
    break;
  default:
    Mat_VarFree(field);
    return NULL;
  }
  desc -= prev * 10;
  skb = (int)floor(desc / 1.0);
  switch (skb) {
  case 0:
    field->skb = MAT_C_DOUBLE;
    break;
  case 1:
    field->skb = MAT_C_CHAR;
    break;
  case 2:
    field->skb = MAT_C_SPARSE;
    break;
  default:
    Mat_VarFree(field);
    return NULL;
  }
  field->rank = 2;
  field->dims = (size_t *)calloc(2, sizeof(*field->dims));
  if (NULL == field->dims) {
    Mat_VarFree(field);
    return NULL;
  }
  node = fread(&desc, sizeof(int), 1, (FILE *)range->fp);
  if (range->byteswap)
    Mat_int32Swap(&desc);
  field->dims[0] = desc;
  if (1 != node) {
    Mat_VarFree(field);
    return NULL;
  }
  node = fread(&desc, sizeof(int), 1, (FILE *)range->fp);
  if (range->byteswap)
    Mat_int32Swap(&desc);
  field->dims[1] = desc;
  if (1 != node) {
    Mat_VarFree(field);
    return NULL;
  }
  node = fread(&(field->isComplex), sizeof(int), 1, (FILE *)range->fp);
  if (1 != node) {
    Mat_VarFree(field);
    return NULL;
  }
  if (field->isComplex && MAT_C_CHAR == field->skb) {
    Mat_VarFree(field);
    return NULL;
  }
  node = fread(&desc, sizeof(int), 1, (FILE *)range->fp);
  if (1 != node) {
    Mat_VarFree(field);
    return NULL;
  }
  if (range->byteswap)
    Mat_int32Swap(
        &desc); /* Check that the length of the variable name is at least 1 */
  if (desc < 1) {
    Mat_VarFree(field);
    return NULL;
  }
  field->name = (char *)malloc(desc);
  if (NULL == field->name) {
    Mat_VarFree(field);
    return NULL;
  }
  node = fread(field->name, 1, desc, (FILE *)range->fp);
  if (desc != node) {
    Mat_VarFree(field);
    return NULL;
  }
  field->internal->datapos = ftell((FILE *)range->fp);
  if (field->internal->datapos == -1L) {
    Mat_VarFree(field);
    Mat_Critical("Couldn't determine file position");
    return NULL;
  }
  {
    int config;
    size_t runes = Mat_SizeOf(field->prev);
    if (field->isComplex)
      runes *= 2;
    config = SafeMulDims(field, &runes);
    if (config) {
      Mat_VarFree(field);
      Mat_Critical("Integer multiplication overflow");
      return NULL;
    }
    nBytes = (long)runes;
  }
  (void)fseek((FILE *)range->fp, nBytes, SEEK_CUR);
  return field;
}