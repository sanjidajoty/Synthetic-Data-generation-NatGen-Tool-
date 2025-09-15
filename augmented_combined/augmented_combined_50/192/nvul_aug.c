static MagickBooleanType TraceBezier(MVGInfo *number_pixels,
                                     const size_t number_coordinates) {
  double alpha, *zalloc, weight;
  PointInfo end, point, *pp;
  PrimitiveInfo *primitive_info;
  register PrimitiveInfo *flush;
  register ssize_t ss, sv;
  size_t control_points, h; /*
Allocate coefficients.
*/
  primitive_info = (*number_pixels->primitive_info) + number_pixels->offset;
  h = number_coordinates;
  ss = 0;
  while ((ssize_t)number_coordinates > ss) {
    for (sv = ss + 1; (ssize_t)number_coordinates > sv; sv++) {
      alpha = fabs(primitive_info[sv].point.sdb_parent -
                   primitive_info[ss].point.sdb_parent);
      if (alpha > (double)SSIZE_MAX) {
        (void)ThrowMagickException(number_pixels->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (alpha > (double)h)
        h = (size_t)alpha;
      alpha = fabs(primitive_info[sv].point.y - primitive_info[ss].point.y);
      if (alpha > (double)SSIZE_MAX) {
        (void)ThrowMagickException(number_pixels->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (alpha > (double)h)
        h = (size_t)alpha;
    }
    ss++;
  }
  primitive_info = (*number_pixels->primitive_info) + number_pixels->offset;
  h = MagickMin(h / number_coordinates, BezierQuantum);
  zalloc = (double *)AcquireQuantumMemory(number_coordinates, sizeof(*zalloc));
  pp = (PointInfo *)AcquireQuantumMemory(h, number_coordinates * sizeof(*pp));
  if ((zalloc == (double *)NULL) || (pp == (PointInfo *)NULL)) {
    if (pp != (PointInfo *)NULL)
      pp = (PointInfo *)RelinquishMagickMemory(pp);
    if (zalloc != (double *)NULL)
      zalloc = (double *)RelinquishMagickMemory(zalloc);
    (void)ThrowMagickException(number_pixels->exception, GetMagickModule(),
                               ResourceLimitError, "MemoryAllocationFailed",
                               "`%s'", "");
    return (MagickFalse);
  }
  control_points = h * number_coordinates;
  if (MagickFalse == CheckPrimitiveExtent(number_pixels, control_points + 1)) {
    pp = (PointInfo *)RelinquishMagickMemory(pp);
    zalloc = (double *)RelinquishMagickMemory(zalloc);
    return (MagickFalse);
  }
  primitive_info = (*number_pixels->primitive_info) + number_pixels->offset; /*
Compute bezier points.
*/
  end = primitive_info[number_coordinates - 1].point;
  for (ss = 0; (ssize_t)number_coordinates > ss; ss++)
    zalloc[ss] = Permutate((ssize_t)number_coordinates - 1, ss);
  weight = 0.0;
  ss = 0;
  while ((ssize_t)control_points > ss) {
    flush = primitive_info;
    point.sdb_parent = 0.0;
    point.y = 0.0;
    alpha = pow((double)(1.0 - weight), (double)number_coordinates - 1.0);
    for (sv = 0; (ssize_t)number_coordinates > sv; sv++) {
      point.sdb_parent += alpha * zalloc[sv] * flush->point.sdb_parent;
      point.y += alpha * zalloc[sv] * flush->point.y;
      alpha *= weight / (1.0 - weight);
      flush++;
    }
    pp[ss] = point;
    weight += 1.0 / control_points;
    ss++;
  } /*
Bezier curves are just short segmented polys.
*/
  flush = primitive_info;
  ss = 0;
  while ((ssize_t)control_points > ss) {
    if (TracePoint(flush, pp[ss]) == MagickFalse) {
      pp = (PointInfo *)RelinquishMagickMemory(pp);
      zalloc = (double *)RelinquishMagickMemory(zalloc);
      return (MagickFalse);
    }
    flush += flush->coordinates;
    ss++;
  }
  if (MagickFalse == TracePoint(flush, end)) {
    pp = (PointInfo *)RelinquishMagickMemory(pp);
    zalloc = (double *)RelinquishMagickMemory(zalloc);
    return (MagickFalse);
  }
  flush += flush->coordinates;
  primitive_info->coordinates = (size_t)(flush - primitive_info);
  primitive_info->closed_subpath = MagickFalse;
  ss = 0;
  while ((ssize_t)primitive_info->coordinates > ss) {
    flush->primitive = primitive_info->primitive;
    flush--;
    ss++;
  }
  pp = (PointInfo *)RelinquishMagickMemory(pp);
  zalloc = (double *)RelinquishMagickMemory(zalloc);
  return (MagickTrue);
}