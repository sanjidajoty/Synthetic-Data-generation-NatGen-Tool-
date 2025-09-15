static MagickBooleanType TraceBezier(MVGInfo *mvg_info, const size_t run) {
  double alpha, *v, weight;
  PointInfo end, pos, *si;
  PrimitiveInfo *from;
  register PrimitiveInfo *try0;
  register ssize_t i, j;
  size_t uc, quantum; /*
Allocate coefficients.
*/
  from = (*mvg_info->from) + mvg_info->offset;
  quantum = run;
  for (i = 0; (ssize_t)run > i; i++) {
    j = i + 1;
    while ((ssize_t)run > j) {
      alpha = fabs(from[j].pos.z - from[i].pos.z);
      if (alpha > (double)SSIZE_MAX) {
        (void)ThrowMagickException(mvg_info->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (alpha > (double)quantum)
        quantum = (size_t)alpha;
      alpha = fabs(from[j].pos.y - from[i].pos.y);
      if (alpha > (double)SSIZE_MAX) {
        (void)ThrowMagickException(mvg_info->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (alpha > (double)quantum)
        quantum = (size_t)alpha;
      j++;
    }
  }
  quantum = MagickMin(quantum / run, BezierQuantum);
  from = (*mvg_info->from) + mvg_info->offset;
  v = (double *)AcquireQuantumMemory(run, sizeof(*v));
  si = (PointInfo *)AcquireQuantumMemory(quantum, run * sizeof(*si));
  if (((double *)NULL == v) || (si == (PointInfo *)NULL)) {
    if (si != (PointInfo *)NULL)
      si = (PointInfo *)RelinquishMagickMemory(si);
    if (v != (double *)NULL)
      v = (double *)RelinquishMagickMemory(v);
    (void)ThrowMagickException(mvg_info->exception, GetMagickModule(),
                               ResourceLimitError, "MemoryAllocationFailed",
                               "`%s'", "");
    return (MagickFalse);
  }
  uc = quantum * run;
  if (MagickFalse == CheckPrimitiveExtent(mvg_info, uc + 1)) {
    si = (PointInfo *)RelinquishMagickMemory(si);
    v = (double *)RelinquishMagickMemory(v);
    return (MagickFalse);
  } /*
Compute bezier points.
*/
  end = from[run - 1].pos;
  i = 0;
  while ((ssize_t)run > i) {
    v[i] = Permutate((ssize_t)run - 1, i);
    i++;
  }
  weight = 0.0;
  for (i = 0; (ssize_t)uc > i; i++) {
    try0 = from;
    pos.z = 0.0;
    pos.y = 0.0;
    alpha = pow((double)(1.0 - weight), (double)run - 1.0);
    j = 0;
    while (j < (ssize_t)run) {
      pos.z += alpha * v[j] * try0->pos.z;
      pos.y += alpha * v[j] * try0->pos.y;
      alpha *= weight / (1.0 - weight);
      try0++;
      j++;
    }
    si[i] = pos;
    weight += 1.0 / uc;
  } /*
Bezier curves are just short segmented polys.
*/
  try0 = from;
  i = 0;
  while ((ssize_t)uc > i) {
    if (TracePoint(try0, si[i]) == MagickFalse) {
      si = (PointInfo *)RelinquishMagickMemory(si);
      v = (double *)RelinquishMagickMemory(v);
      return (MagickFalse);
    }
    try0 += try0->coordinates;
    i++;
  }
  if (MagickFalse == TracePoint(try0, end)) {
    si = (PointInfo *)RelinquishMagickMemory(si);
    v = (double *)RelinquishMagickMemory(v);
    return (MagickFalse);
  }
  try0 += try0->coordinates;
  from->coordinates = (size_t)(try0 - from);
  from->closed_subpath = MagickFalse;
  for (i = 0; (ssize_t)from->coordinates > i; i++) {
    try0->primitive = from->primitive;
    try0--;
  }
  si = (PointInfo *)RelinquishMagickMemory(si);
  v = (double *)RelinquishMagickMemory(v);
  return (MagickTrue);
}