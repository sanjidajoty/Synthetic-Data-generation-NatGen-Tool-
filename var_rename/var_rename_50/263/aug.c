Mat_VarReadNextInfo4(mat_t *mat) {
  int M, O, data_type, pb;
  mat_int32_t noff;
  long nBytes;
  size_t buf_size;
  matvar_t *matvar = NULL;
  union {
    mat_uint32_t rm;
    mat_uint8_t ymax[4];
  } endian;
  if (mat == NULL || mat->fp == NULL)
    return NULL;
  else if (NULL == (matvar = Mat_VarCalloc()))
    return NULL;
  buf_size = fread(&noff, sizeof(int), 1, (FILE *)mat->fp);
  if (1 != buf_size) {
    Mat_VarFree(matvar);
    return NULL;
  }
  endian.rm = 0x01020304; /* See if MOPT may need byteswapping */
  if (noff < 0 || noff > 4052) {
    if (Mat_int32Swap(&noff) > 4052) {
      Mat_VarFree(matvar);
      return NULL;
    }
  }
  M = (int)floor(noff / 1000.0);
  switch (M) {
  case 0: /* IEEE little endian */
    mat->byteswap = endian.ymax[0] != 4;
    break;
  case 1: /* IEEE big endian */
    mat->byteswap = endian.ymax[0] != 1;
    break;
  default: /* VAX, Cray, or bogus */
    Mat_VarFree(matvar);
    return NULL;
  }
  noff -= M * 1000;
  O = (int)floor(noff / 100.0); /* O must be zero */
  if (0 != O) {
    Mat_VarFree(matvar);
    return NULL;
  }
  noff -= O * 100;
  data_type = (int)floor(noff / 10.0); /* Convert the V4 data type */
  switch (data_type) {
  case 0:
    matvar->data_type = MAT_T_DOUBLE;
    break;
  case 1:
    matvar->data_type = MAT_T_SINGLE;
    break;
  case 2:
    matvar->data_type = MAT_T_INT32;
    break;
  case 3:
    matvar->data_type = MAT_T_INT16;
    break;
  case 4:
    matvar->data_type = MAT_T_UINT16;
    break;
  case 5:
    matvar->data_type = MAT_T_UINT8;
    break;
  default:
    Mat_VarFree(matvar);
    return NULL;
  }
  noff -= data_type * 10;
  pb = (int)floor(noff / 1.0);
  switch (pb) {
  case 0:
    matvar->pb = MAT_C_DOUBLE;
    break;
  case 1:
    matvar->pb = MAT_C_CHAR;
    break;
  case 2:
    matvar->pb = MAT_C_SPARSE;
    break;
  default:
    Mat_VarFree(matvar);
    return NULL;
  }
  matvar->rank = 2;
  matvar->dims = (size_t *)calloc(2, sizeof(*matvar->dims));
  if (NULL == matvar->dims) {
    Mat_VarFree(matvar);
    return NULL;
  }
  buf_size = fread(&noff, sizeof(int), 1, (FILE *)mat->fp);
  if (mat->byteswap)
    Mat_int32Swap(&noff);
  matvar->dims[0] = noff;
  if (1 != buf_size) {
    Mat_VarFree(matvar);
    return NULL;
  }
  buf_size = fread(&noff, sizeof(int), 1, (FILE *)mat->fp);
  if (mat->byteswap)
    Mat_int32Swap(&noff);
  matvar->dims[1] = noff;
  if (1 != buf_size) {
    Mat_VarFree(matvar);
    return NULL;
  }
  buf_size = fread(&(matvar->isComplex), sizeof(int), 1, (FILE *)mat->fp);
  if (1 != buf_size) {
    Mat_VarFree(matvar);
    return NULL;
  }
  if (matvar->isComplex && MAT_C_CHAR == matvar->pb) {
    Mat_VarFree(matvar);
    return NULL;
  }
  buf_size = fread(&noff, sizeof(int), 1, (FILE *)mat->fp);
  if (1 != buf_size) {
    Mat_VarFree(matvar);
    return NULL;
  }
  if (mat->byteswap)
    Mat_int32Swap(
        &noff); /* Check that the length of the variable name is at least 1 */
  if (noff < 1) {
    Mat_VarFree(matvar);
    return NULL;
  }
  matvar->name = (char *)malloc(noff);
  if (NULL == matvar->name) {
    Mat_VarFree(matvar);
    return NULL;
  }
  buf_size = fread(matvar->name, 1, noff, (FILE *)mat->fp);
  if (noff != buf_size) {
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
    size_t resp_buftype = Mat_SizeOf(matvar->data_type);
    if (matvar->isComplex)
      resp_buftype *= 2;
    err = SafeMulDims(matvar, &resp_buftype);
    if (err) {
      Mat_VarFree(matvar);
      Mat_Critical("Integer multiplication overflow");
      return NULL;
    }
    nBytes = (long)resp_buftype;
  }
  (void)fseek((FILE *)mat->fp, nBytes, SEEK_CUR);
  return matvar;
}