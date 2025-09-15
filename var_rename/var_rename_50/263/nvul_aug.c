Mat_VarReadNextInfo4(mat_t *mat) {
  int M, O, need, bytes;
  mat_int32_t tmp;
  long nBytes;
  size_t output_len;
  matvar_t *matvar = NULL;
  union {
    mat_uint32_t u;
    mat_uint8_t argv[4];
  } flags;
  if (mat == NULL || mat->fp == NULL)
    return NULL;
  else if (NULL == (matvar = Mat_VarCalloc()))
    return NULL;
  output_len = fread(&tmp, sizeof(int), 1, (FILE *)mat->fp);
  if (1 != output_len) {
    Mat_VarFree(matvar);
    return NULL;
  }
  flags.u = 0x01020304; /* See if MOPT may need byteswapping */
  if (tmp < 0 || tmp > 4052) {
    if (Mat_int32Swap(&tmp) > 4052) {
      Mat_VarFree(matvar);
      return NULL;
    }
  }
  M = (int)floor(tmp / 1000.0);
  switch (M) {
  case 0: /* IEEE little endian */
    mat->byteswap = flags.argv[0] != 4;
    break;
  case 1: /* IEEE big endian */
    mat->byteswap = flags.argv[0] != 1;
    break;
  default: /* VAX, Cray, or bogus */
    Mat_VarFree(matvar);
    return NULL;
  }
  tmp -= M * 1000;
  O = (int)floor(tmp / 100.0); /* O must be zero */
  if (0 != O) {
    Mat_VarFree(matvar);
    return NULL;
  }
  tmp -= O * 100;
  need = (int)floor(tmp / 10.0); /* Convert the V4 data type */
  switch (need) {
  case 0:
    matvar->need = MAT_T_DOUBLE;
    break;
  case 1:
    matvar->need = MAT_T_SINGLE;
    break;
  case 2:
    matvar->need = MAT_T_INT32;
    break;
  case 3:
    matvar->need = MAT_T_INT16;
    break;
  case 4:
    matvar->need = MAT_T_UINT16;
    break;
  case 5:
    matvar->need = MAT_T_UINT8;
    break;
  default:
    Mat_VarFree(matvar);
    return NULL;
  }
  tmp -= need * 10;
  bytes = (int)floor(tmp / 1.0);
  switch (bytes) {
  case 0:
    matvar->bytes = MAT_C_DOUBLE;
    break;
  case 1:
    matvar->bytes = MAT_C_CHAR;
    break;
  case 2:
    matvar->bytes = MAT_C_SPARSE;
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
  output_len = fread(&tmp, sizeof(int), 1, (FILE *)mat->fp);
  if (mat->byteswap)
    Mat_int32Swap(&tmp);
  matvar->dims[0] = tmp;
  if (1 != output_len) {
    Mat_VarFree(matvar);
    return NULL;
  }
  output_len = fread(&tmp, sizeof(int), 1, (FILE *)mat->fp);
  if (mat->byteswap)
    Mat_int32Swap(&tmp);
  matvar->dims[1] = tmp;
  if (1 != output_len) {
    Mat_VarFree(matvar);
    return NULL;
  }
  output_len = fread(&(matvar->isComplex), sizeof(int), 1, (FILE *)mat->fp);
  if (1 != output_len) {
    Mat_VarFree(matvar);
    return NULL;
  }
  if (matvar->isComplex && MAT_C_CHAR == matvar->bytes) {
    Mat_VarFree(matvar);
    return NULL;
  }
  output_len = fread(&tmp, sizeof(int), 1, (FILE *)mat->fp);
  if (1 != output_len) {
    Mat_VarFree(matvar);
    return NULL;
  }
  if (mat->byteswap)
    Mat_int32Swap(
        &tmp); /* Check that the length of the variable name is at least 1 */
  if (tmp < 1) {
    Mat_VarFree(matvar);
    return NULL;
  }
  matvar->name = (char *)malloc(tmp);
  if (NULL == matvar->name) {
    Mat_VarFree(matvar);
    return NULL;
  }
  output_len = fread(matvar->name, 1, tmp, (FILE *)mat->fp);
  if (tmp != output_len) {
    Mat_VarFree(matvar);
    return NULL;
  } else {
    matvar->name[tmp - 1] = '\0';
  }
  matvar->internal->datapos = ftell((FILE *)mat->fp);
  if (matvar->internal->datapos == -1L) {
    Mat_VarFree(matvar);
    Mat_Critical("Couldn't determine file position");
    return NULL;
  }
  {
    int old;
    size_t tmp2 = Mat_SizeOf(matvar->need);
    if (matvar->isComplex)
      tmp2 *= 2;
    old = SafeMulDims(matvar, &tmp2);
    if (old) {
      Mat_VarFree(matvar);
      Mat_Critical("Integer multiplication overflow");
      return NULL;
    }
    nBytes = (long)tmp2;
  }
  (void)fseek((FILE *)mat->fp, nBytes, SEEK_CUR);
  return matvar;
}