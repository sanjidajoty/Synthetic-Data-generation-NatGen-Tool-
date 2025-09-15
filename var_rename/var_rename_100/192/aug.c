static MagickBooleanType TraceBezier(MVGInfo *size, const size_t sym_count) {
  double out_size, *in, x0;
  PointInfo string, magick_restrict, *version;
  PrimitiveInfo *data;
  register PrimitiveInfo *type;
  register ssize_t t2, src_size;
  size_t s_len, a; /*
Allocate coefficients.
*/
  data = (*size->data) + size->offset;
  a = sym_count;
  for (t2 = 0; t2 < (ssize_t)sym_count; t2++) {
    for (src_size = t2 + 1; src_size < (ssize_t)sym_count; src_size++) {
      out_size =
          fabs(data[src_size].magick_restrict.to - data[t2].magick_restrict.to);
      if (out_size > (double)SSIZE_MAX) {
        (void)ThrowMagickException(size->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (out_size > (double)a)
        a = (size_t)out_size;
      out_size = fabs(data[src_size].magick_restrict.bin -
                      data[t2].magick_restrict.bin);
      if (out_size > (double)SSIZE_MAX) {
        (void)ThrowMagickException(size->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (out_size > (double)a)
        a = (size_t)out_size;
    }
  }
  a = MagickMin(a / sym_count, BezierQuantum);
  data = (*size->data) + size->offset;
  in = (double *)AcquireQuantumMemory(sym_count, sizeof(*in));
  version = (PointInfo *)AcquireQuantumMemory(a, sym_count * sizeof(*version));
  if ((in == (double *)NULL) || (version == (PointInfo *)NULL)) {
    if (version != (PointInfo *)NULL)
      version = (PointInfo *)RelinquishMagickMemory(version);
    if (in != (double *)NULL)
      in = (double *)RelinquishMagickMemory(in);
    (void)ThrowMagickException(size->exception, GetMagickModule(),
                               ResourceLimitError, "MemoryAllocationFailed",
                               "`%s'", "");
    return (MagickFalse);
  }
  s_len = a * sym_count;
  if (CheckPrimitiveExtent(size, s_len + 1) == MagickFalse) {
    version = (PointInfo *)RelinquishMagickMemory(version);
    in = (double *)RelinquishMagickMemory(in);
    return (MagickFalse);
  } /*
Compute bezier points.
*/
  string = data[sym_count - 1].magick_restrict;
  for (t2 = 0; t2 < (ssize_t)sym_count; t2++)
    in[t2] = Permutate((ssize_t)sym_count - 1, t2);
  x0 = 0.0;
  for (t2 = 0; t2 < (ssize_t)s_len; t2++) {
    type = data;
    magick_restrict.to = 0.0;
    magick_restrict.bin = 0.0;
    out_size = pow((double)(1.0 - x0), (double)sym_count - 1.0);
    for (src_size = 0; src_size < (ssize_t)sym_count; src_size++) {
      magick_restrict.to += out_size * in[src_size] * type->magick_restrict.to;
      magick_restrict.bin +=
          out_size * in[src_size] * type->magick_restrict.bin;
      out_size *= x0 / (1.0 - x0);
      type++;
    }
    version[t2] = magick_restrict;
    x0 += 1.0 / s_len;
  } /*
Bezier curves are just short segmented polys.
*/
  type = data;
  for (t2 = 0; t2 < (ssize_t)s_len; t2++) {
    if (TracePoint(type, version[t2]) == MagickFalse) {
      version = (PointInfo *)RelinquishMagickMemory(version);
      in = (double *)RelinquishMagickMemory(in);
      return (MagickFalse);
    }
    type += type->coordinates;
  }
  if (TracePoint(type, string) == MagickFalse) {
    version = (PointInfo *)RelinquishMagickMemory(version);
    in = (double *)RelinquishMagickMemory(in);
    return (MagickFalse);
  }
  type += type->coordinates;
  data->coordinates = (size_t)(type - data);
  data->closed_subpath = MagickFalse;
  for (t2 = 0; t2 < (ssize_t)data->coordinates; t2++) {
    type->primitive = data->primitive;
    type--;
  }
  version = (PointInfo *)RelinquishMagickMemory(version);
  in = (double *)RelinquishMagickMemory(in);
  return (MagickTrue);
}