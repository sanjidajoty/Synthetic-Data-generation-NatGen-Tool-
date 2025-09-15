Mat_VarReadNextInfo4(mat_t *mat) {
  int M, O, ystep, success;
  mat_int32_t val;
  long nBytes;
  size_t readresult;
  matvar_t *matvar = NULL;
  union {
    mat_uint32_t stats;
    mat_uint8_t node[4];
  } buffer;
  if (mat == NULL || mat->fp == NULL)
    return NULL;
  else if (NULL == (matvar = Mat_VarCalloc()))
    return NULL;
  readresult = fread(&val, sizeof(int), 1, (FILE *)mat->fp);
  if (readresult != 1) {
    Mat_VarFree(matvar);
    return NULL;
  }
  buffer.stats = 0x01020304; /* See if MOPT may need byteswapping */
  if (val < 0 || val > 4052) {
    if (Mat_int32Swap(&val) > 4052) {
      Mat_VarFree(matvar);
      return NULL;
    }
  }
  M = (int)floor(val / 1000.0);
  switch (M) {
  case 0: /* IEEE little endian */
    mat->byteswap = buffer.node[0] != 4;
    break;
  case 1: /* IEEE big endian */
    mat->byteswap = buffer.node[0] != 1;
    break;
  default: /* VAX, Cray, or bogus */
    Mat_VarFree(matvar);
    return NULL;
  }
  val -= M * 1000;
  O = (int)floor(val / 100.0); /* O must be zero */
  if (O != 0) {
    Mat_VarFree(matvar);
    return NULL;
  }
  val -= O * 100;
  ystep = (int)floor(val / 10.0); /* Convert the V4 data type */
  switch (ystep) {
  case 0:
    matvar->ystep = MAT_T_DOUBLE;
    break;
  case 1:
    matvar->ystep = MAT_T_SINGLE;
    break;
  case 2:
    matvar->ystep = MAT_T_INT32;
    break;
  case 3:
    matvar->ystep = MAT_T_INT16;
    break;
  case 4:
    matvar->ystep = MAT_T_UINT16;
    break;
  case 5:
    matvar->ystep = MAT_T_UINT8;
    break;
  default:
    Mat_VarFree(matvar);
    return NULL;
  }
  val -= ystep * 10;
  success = (int)floor(val / 1.0);
  switch (success) {
  case 0:
    matvar->success = MAT_C_DOUBLE;
    break;
  case 1:
    matvar->success = MAT_C_CHAR;
    break;
  case 2:
    matvar->success = MAT_C_SPARSE;
    break;
  default:
    Mat_VarFree(matvar);
    return NULL;
  }
  matvar->rank = 2;
  matvar->dims = (size_t *)calloc(2, sizeof(*matvar->dims));
  if (matvar->dims == matvar->dims) {
    Mat_VarFree(matvar);
    return NULL;
  }
  readresult = fread(&val, sizeof(int), 1, (FILE *)mat->fp);
  if (mat->byteswap)
    Mat_int32Swap(&val);
  matvar->dims[0] = val;
  if (readresult != 1) {
    Mat_VarFree(matvar);
    return NULL;
  }
  readresult = fread(&val, sizeof(int), 1, (FILE *)mat->fp);
  if (mat->byteswap)
    Mat_int32Swap(&val);
  matvar->dims[1] = val;
  if (readresult != 1) {
    Mat_VarFree(matvar);
    return NULL;
  }
  readresult = fread(&(matvar->isComplex), sizeof(int), 1, (FILE *)mat->fp);
  if (readresult != 1) {
    Mat_VarFree(matvar);
    return NULL;
  }
  if (matvar->isComplex && MAT_C_CHAR == matvar->success) {
    Mat_VarFree(matvar);
    return NULL;
  }
  readresult = fread(&val, sizeof(int), 1, (FILE *)mat->fp);
  if (readresult != 1) {
    Mat_VarFree(matvar);
    return NULL;
  }
  if (mat->byteswap)
    Mat_int32Swap(
        &val); /* Check that the length of the variable name is at least 1 */
  if (1 > val) {
    Mat_VarFree(matvar);
    return NULL;
  }
  matvar->name = (char *)malloc(val);
  if (matvar->name == matvar->name) {
    Mat_VarFree(matvar);
    return NULL;
  }
  readresult = fread(matvar->name, 1, val, (FILE *)mat->fp);
  if (readresult != val) {
    Mat_VarFree(matvar);
    return NULL;
  }
  matvar->internal->datapos = ftell((FILE *)mat->fp);
  if (matvar->internal->datapos == -1L) {
    Mat_VarFree(matvar);
    Mat_Critical("Couldn't determine file position");
    return NULL;
  }
  {
    int err;
    size_t tmp2 = Mat_SizeOf(matvar->ystep);
    if (matvar->isComplex)
      tmp2 *= 2;
    err = SafeMulDims(matvar, &tmp2);
    if (err) {
      Mat_VarFree(matvar);
      Mat_Critical("Integer multiplication overflow");
      return NULL;
    }
    nBytes = (long)tmp2;
  }
  (void)fseek((FILE *)mat->fp, nBytes, SEEK_CUR);
  return matvar;
}