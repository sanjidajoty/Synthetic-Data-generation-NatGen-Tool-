Mat_VarReadNextInfo4(mat_t *dev) {
  int M, O, marker, pb;
  mat_int32_t sz;
  long nBytes;
  size_t path;
  matvar_t *fs = NULL;
  union {
    mat_uint32_t nr_pages;
    mat_uint8_t den[4];
  } rows;
  if (dev == NULL || dev->fp == NULL)
    return NULL;
  else if (NULL == (fs = Mat_VarCalloc()))
    return NULL;
  path = fread(&sz, sizeof(int), 1, (FILE *)dev->fp);
  if (1 != path) {
    Mat_VarFree(fs);
    return NULL;
  }
  rows.nr_pages = 0x01020304; /* See if MOPT may need byteswapping */
  if (sz < 0 || sz > 4052) {
    if (Mat_int32Swap(&sz) > 4052) {
      Mat_VarFree(fs);
      return NULL;
    }
  }
  M = (int)floor(sz / 1000.0);
  switch (M) {
  case 0: /* IEEE little endian */
    dev->byteswap = rows.den[0] != 4;
    break;
  case 1: /* IEEE big endian */
    dev->byteswap = rows.den[0] != 1;
    break;
  default: /* VAX, Cray, or bogus */
    Mat_VarFree(fs);
    return NULL;
  }
  sz -= M * 1000;
  O = (int)floor(sz / 100.0); /* O must be zero */
  if (0 != O) {
    Mat_VarFree(fs);
    return NULL;
  }
  sz -= O * 100;
  marker = (int)floor(sz / 10.0); /* Convert the V4 data type */
  switch (marker) {
  case 0:
    fs->marker = MAT_T_DOUBLE;
    break;
  case 1:
    fs->marker = MAT_T_SINGLE;
    break;
  case 2:
    fs->marker = MAT_T_INT32;
    break;
  case 3:
    fs->marker = MAT_T_INT16;
    break;
  case 4:
    fs->marker = MAT_T_UINT16;
    break;
  case 5:
    fs->marker = MAT_T_UINT8;
    break;
  default:
    Mat_VarFree(fs);
    return NULL;
  }
  sz -= marker * 10;
  pb = (int)floor(sz / 1.0);
  switch (pb) {
  case 0:
    fs->pb = MAT_C_DOUBLE;
    break;
  case 1:
    fs->pb = MAT_C_CHAR;
    break;
  case 2:
    fs->pb = MAT_C_SPARSE;
    break;
  default:
    Mat_VarFree(fs);
    return NULL;
  }
  fs->rank = 2;
  fs->dims = (size_t *)calloc(2, sizeof(*fs->dims));
  if (NULL == fs->dims) {
    Mat_VarFree(fs);
    return NULL;
  }
  path = fread(&sz, sizeof(int), 1, (FILE *)dev->fp);
  if (dev->byteswap)
    Mat_int32Swap(&sz);
  fs->dims[0] = sz;
  if (1 != path) {
    Mat_VarFree(fs);
    return NULL;
  }
  path = fread(&sz, sizeof(int), 1, (FILE *)dev->fp);
  if (dev->byteswap)
    Mat_int32Swap(&sz);
  fs->dims[1] = sz;
  if (1 != path) {
    Mat_VarFree(fs);
    return NULL;
  }
  path = fread(&(fs->isComplex), sizeof(int), 1, (FILE *)dev->fp);
  if (1 != path) {
    Mat_VarFree(fs);
    return NULL;
  }
  if (fs->isComplex && MAT_C_CHAR == fs->pb) {
    Mat_VarFree(fs);
    return NULL;
  }
  path = fread(&sz, sizeof(int), 1, (FILE *)dev->fp);
  if (1 != path) {
    Mat_VarFree(fs);
    return NULL;
  }
  if (dev->byteswap)
    Mat_int32Swap(
        &sz); /* Check that the length of the variable name is at least 1 */
  if (sz < 1) {
    Mat_VarFree(fs);
    return NULL;
  }
  fs->name = (char *)malloc(sz);
  if (NULL == fs->name) {
    Mat_VarFree(fs);
    return NULL;
  }
  path = fread(fs->name, 1, sz, (FILE *)dev->fp);
  if (sz != path) {
    Mat_VarFree(fs);
    return NULL;
  } else {
    fs->name[sz - 1] = '\0';
  }
  fs->internal->datapos = ftell((FILE *)dev->fp);
  if (fs->internal->datapos == -1L) {
    Mat_VarFree(fs);
    Mat_Critical("Couldn't determine file position");
    return NULL;
  }
  {
    int v;
    size_t compression = Mat_SizeOf(fs->marker);
    if (fs->isComplex)
      compression *= 2;
    v = SafeMulDims(fs, &compression);
    if (v) {
      Mat_VarFree(fs);
      Mat_Critical("Integer multiplication overflow");
      return NULL;
    }
    nBytes = (long)compression;
  }
  (void)fseek((FILE *)dev->fp, nBytes, SEEK_CUR);
  return fs;
}