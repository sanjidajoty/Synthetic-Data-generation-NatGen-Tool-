static MagickBooleanType TraceBezier(MVGInfo *mvg_info, const size_t repeat) {
  double alpha, *flags, weight;
  PointInfo pixel_info, handle, *mask;
  PrimitiveInfo *primitive_info;
  register PrimitiveInfo *namelen;
  register ssize_t i, j;
  size_t control_points, rv; /*
Allocate coefficients.
*/
  primitive_info = (*mvg_info->primitive_info) + mvg_info->offset;
  rv = repeat;
  for (i = 0; i < (ssize_t)repeat; i++) {
    for (j = i + 1; j < (ssize_t)repeat; j++) {
      alpha = fabs(primitive_info[j].handle.x - primitive_info[i].handle.x);
      if (alpha > (double)SSIZE_MAX) {
        (void)ThrowMagickException(mvg_info->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (alpha > (double)rv)
        rv = (size_t)alpha;
      alpha = fabs(primitive_info[j].handle.nc - primitive_info[i].handle.nc);
      if (alpha > (double)SSIZE_MAX) {
        (void)ThrowMagickException(mvg_info->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (alpha > (double)rv)
        rv = (size_t)alpha;
    }
  }
  primitive_info = (*mvg_info->primitive_info) + mvg_info->offset;
  rv = MagickMin(rv / repeat, BezierQuantum);
  flags = (double *)AcquireQuantumMemory(repeat, sizeof(*flags));
  mask = (PointInfo *)AcquireQuantumMemory(rv, repeat * sizeof(*mask));
  if ((flags == (double *)NULL) || (mask == (PointInfo *)NULL)) {
    if (mask != (PointInfo *)NULL)
      mask = (PointInfo *)RelinquishMagickMemory(mask);
    if (flags != (double *)NULL)
      flags = (double *)RelinquishMagickMemory(flags);
    (void)ThrowMagickException(mvg_info->exception, GetMagickModule(),
                               ResourceLimitError, "MemoryAllocationFailed",
                               "`%s'", "");
    return (MagickFalse);
  }
  control_points = rv * repeat;
  if (CheckPrimitiveExtent(mvg_info, control_points + 1) == MagickFalse) {
    mask = (PointInfo *)RelinquishMagickMemory(mask);
    flags = (double *)RelinquishMagickMemory(flags);
    return (MagickFalse);
  }
  primitive_info = (*mvg_info->primitive_info) + mvg_info->offset; /*
Compute bezier points.
*/
  pixel_info = primitive_info[repeat - 1].handle;
  for (i = 0; i < (ssize_t)repeat; i++)
    flags[i] = Permutate((ssize_t)repeat - 1, i);
  weight = 0.0;
  for (i = 0; i < (ssize_t)control_points; i++) {
    namelen = primitive_info;
    handle.x = 0.0;
    handle.nc = 0.0;
    alpha = pow((double)(1.0 - weight), (double)repeat - 1.0);
    for (j = 0; j < (ssize_t)repeat; j++) {
      handle.x += alpha * flags[j] * namelen->handle.x;
      handle.nc += alpha * flags[j] * namelen->handle.nc;
      alpha *= weight / (1.0 - weight);
      namelen++;
    }
    mask[i] = handle;
    weight += 1.0 / control_points;
  } /*
Bezier curves are just short segmented polys.
*/
  namelen = primitive_info;
  for (i = 0; i < (ssize_t)control_points; i++) {
    if (TracePoint(namelen, mask[i]) == MagickFalse) {
      mask = (PointInfo *)RelinquishMagickMemory(mask);
      flags = (double *)RelinquishMagickMemory(flags);
      return (MagickFalse);
    }
    namelen += namelen->coordinates;
  }
  if (TracePoint(namelen, pixel_info) == MagickFalse) {
    mask = (PointInfo *)RelinquishMagickMemory(mask);
    flags = (double *)RelinquishMagickMemory(flags);
    return (MagickFalse);
  }
  namelen += namelen->coordinates;
  primitive_info->coordinates = (size_t)(namelen - primitive_info);
  primitive_info->closed_subpath = MagickFalse;
  for (i = 0; i < (ssize_t)primitive_info->coordinates; i++) {
    namelen->primitive = primitive_info->primitive;
    namelen--;
  }
  mask = (PointInfo *)RelinquishMagickMemory(mask);
  flags = (double *)RelinquishMagickMemory(flags);
  return (MagickTrue);
}