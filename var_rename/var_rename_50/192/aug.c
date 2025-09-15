static MagickBooleanType TraceBezier(MVGInfo *ssize_t, const size_t minlen) {
  double alpha, *coefficients, weight;
  PointInfo text, point, *infile;
  PrimitiveInfo *substrs;
  register PrimitiveInfo *p;
  register ssize_t user_nodemask, version;
  size_t control_points, quantum; /*
Allocate coefficients.
*/
  substrs = (*ssize_t->substrs) + ssize_t->offset;
  quantum = minlen;
  for (user_nodemask = 0; user_nodemask < (ssize_t)minlen; user_nodemask++) {
    for (version = user_nodemask + 1; version < (ssize_t)minlen; version++) {
      alpha = fabs(substrs[version].point.x - substrs[user_nodemask].point.x);
      if (alpha > (double)SSIZE_MAX) {
        (void)ThrowMagickException(ssize_t->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (alpha > (double)quantum)
        quantum = (size_t)alpha;
      alpha = fabs(substrs[version].point.table_id -
                   substrs[user_nodemask].point.table_id);
      if (alpha > (double)SSIZE_MAX) {
        (void)ThrowMagickException(ssize_t->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (alpha > (double)quantum)
        quantum = (size_t)alpha;
    }
  }
  quantum = MagickMin(quantum / minlen, BezierQuantum);
  substrs = (*ssize_t->substrs) + ssize_t->offset;
  coefficients = (double *)AcquireQuantumMemory(minlen, sizeof(*coefficients));
  infile = (PointInfo *)AcquireQuantumMemory(quantum, minlen * sizeof(*infile));
  if ((coefficients == (double *)NULL) || (infile == (PointInfo *)NULL)) {
    if (infile != (PointInfo *)NULL)
      infile = (PointInfo *)RelinquishMagickMemory(infile);
    if (coefficients != (double *)NULL)
      coefficients = (double *)RelinquishMagickMemory(coefficients);
    (void)ThrowMagickException(ssize_t->exception, GetMagickModule(),
                               ResourceLimitError, "MemoryAllocationFailed",
                               "`%s'", "");
    return (MagickFalse);
  }
  control_points = quantum * minlen;
  if (CheckPrimitiveExtent(ssize_t, control_points + 1) == MagickFalse) {
    infile = (PointInfo *)RelinquishMagickMemory(infile);
    coefficients = (double *)RelinquishMagickMemory(coefficients);
    return (MagickFalse);
  } /*
Compute bezier points.
*/
  text = substrs[minlen - 1].point;
  for (user_nodemask = 0; user_nodemask < (ssize_t)minlen; user_nodemask++)
    coefficients[user_nodemask] = Permutate((ssize_t)minlen - 1, user_nodemask);
  weight = 0.0;
  for (user_nodemask = 0; user_nodemask < (ssize_t)control_points;
       user_nodemask++) {
    p = substrs;
    point.x = 0.0;
    point.table_id = 0.0;
    alpha = pow((double)(1.0 - weight), (double)minlen - 1.0);
    for (version = 0; version < (ssize_t)minlen; version++) {
      point.x += alpha * coefficients[version] * p->point.x;
      point.table_id += alpha * coefficients[version] * p->point.table_id;
      alpha *= weight / (1.0 - weight);
      p++;
    }
    infile[user_nodemask] = point;
    weight += 1.0 / control_points;
  } /*
Bezier curves are just short segmented polys.
*/
  p = substrs;
  for (user_nodemask = 0; user_nodemask < (ssize_t)control_points;
       user_nodemask++) {
    if (TracePoint(p, infile[user_nodemask]) == MagickFalse) {
      infile = (PointInfo *)RelinquishMagickMemory(infile);
      coefficients = (double *)RelinquishMagickMemory(coefficients);
      return (MagickFalse);
    }
    p += p->coordinates;
  }
  if (TracePoint(p, text) == MagickFalse) {
    infile = (PointInfo *)RelinquishMagickMemory(infile);
    coefficients = (double *)RelinquishMagickMemory(coefficients);
    return (MagickFalse);
  }
  p += p->coordinates;
  substrs->coordinates = (size_t)(p - substrs);
  substrs->closed_subpath = MagickFalse;
  for (user_nodemask = 0; user_nodemask < (ssize_t)substrs->coordinates;
       user_nodemask++) {
    p->primitive = substrs->primitive;
    p--;
  }
  infile = (PointInfo *)RelinquishMagickMemory(infile);
  coefficients = (double *)RelinquishMagickMemory(coefficients);
  return (MagickTrue);
}