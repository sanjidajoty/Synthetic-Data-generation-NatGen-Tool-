static MagickBooleanType TraceBezier(MVGInfo *index, const size_t unknown5) {
  double np, *vstart, maxcount;
  PointInfo threshold_view, position, *row;
  PrimitiveInfo *tiff;
  register PrimitiveInfo *entry;
  register ssize_t sections, ret;
  size_t val, compression; /*
Allocate coefficients.
*/
  tiff = (*index->tiff) + index->offset;
  compression = unknown5;
  for (sections = 0; sections < (ssize_t)unknown5; sections++) {
    for (ret = sections + 1; ret < (ssize_t)unknown5; ret++) {
      np = fabs(tiff[ret].position.profile - tiff[sections].position.profile);
      if (np > (double)SSIZE_MAX) {
        (void)ThrowMagickException(index->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (np > (double)compression)
        compression = (size_t)np;
      np = fabs(tiff[ret].position.self - tiff[sections].position.self);
      if (np > (double)SSIZE_MAX) {
        (void)ThrowMagickException(index->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if (np > (double)compression)
        compression = (size_t)np;
    }
  }
  tiff = (*index->tiff) + index->offset;
  compression = MagickMin(compression / unknown5, BezierQuantum);
  vstart = (double *)AcquireQuantumMemory(unknown5, sizeof(*vstart));
  row = (PointInfo *)AcquireQuantumMemory(compression, unknown5 * sizeof(*row));
  if ((vstart == (double *)NULL) || (row == (PointInfo *)NULL)) {
    if (row != (PointInfo *)NULL)
      row = (PointInfo *)RelinquishMagickMemory(row);
    if (vstart != (double *)NULL)
      vstart = (double *)RelinquishMagickMemory(vstart);
    (void)ThrowMagickException(index->exception, GetMagickModule(),
                               ResourceLimitError, "MemoryAllocationFailed",
                               "`%s'", "");
    return (MagickFalse);
  }
  val = compression * unknown5;
  if (CheckPrimitiveExtent(index, val + 1) == MagickFalse) {
    row = (PointInfo *)RelinquishMagickMemory(row);
    vstart = (double *)RelinquishMagickMemory(vstart);
    return (MagickFalse);
  }
  tiff = (*index->tiff) + index->offset; /*
Compute bezier points.
*/
  threshold_view = tiff[unknown5 - 1].position;
  for (sections = 0; sections < (ssize_t)unknown5; sections++)
    vstart[sections] = Permutate((ssize_t)unknown5 - 1, sections);
  maxcount = 0.0;
  for (sections = 0; sections < (ssize_t)val; sections++) {
    entry = tiff;
    position.profile = 0.0;
    position.self = 0.0;
    np = pow((double)(1.0 - maxcount), (double)unknown5 - 1.0);
    for (ret = 0; ret < (ssize_t)unknown5; ret++) {
      position.profile += np * vstart[ret] * entry->position.profile;
      position.self += np * vstart[ret] * entry->position.self;
      np *= maxcount / (1.0 - maxcount);
      entry++;
    }
    row[sections] = position;
    maxcount += 1.0 / val;
  } /*
Bezier curves are just short segmented polys.
*/
  entry = tiff;
  for (sections = 0; sections < (ssize_t)val; sections++) {
    if (TracePoint(entry, row[sections]) == MagickFalse) {
      row = (PointInfo *)RelinquishMagickMemory(row);
      vstart = (double *)RelinquishMagickMemory(vstart);
      return (MagickFalse);
    }
    entry += entry->coordinates;
  }
  if (TracePoint(entry, threshold_view) == MagickFalse) {
    row = (PointInfo *)RelinquishMagickMemory(row);
    vstart = (double *)RelinquishMagickMemory(vstart);
    return (MagickFalse);
  }
  entry += entry->coordinates;
  tiff->coordinates = (size_t)(entry - tiff);
  tiff->closed_subpath = MagickFalse;
  for (sections = 0; sections < (ssize_t)tiff->coordinates; sections++) {
    entry->primitive = tiff->primitive;
    entry--;
  }
  row = (PointInfo *)RelinquishMagickMemory(row);
  vstart = (double *)RelinquishMagickMemory(vstart);
  return (MagickTrue);
}