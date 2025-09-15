static MagickBooleanType TraceBezier(MVGInfo *t, const size_t opt) {
  double fmt, *magick_restrict, samples_per_pixel;
  PointInfo b, y1, *pirlvl;
  PrimitiveInfo *subtype;
  register PrimitiveInfo *ldblk;
  register ssize_t needle, std;
  size_t key, bus; /*
Allocate coefficients.
*/
  subtype = (*t->subtype) + t->offset;
  bus = opt;
  for (needle = 0; (ssize_t)opt > needle; needle++) {
    std = needle + 1;
    while ((ssize_t)opt > std) {
      fmt = fabs(subtype[std].y1.debug - subtype[needle].y1.debug);
      if ((double)SSIZE_MAX < fmt) {
        (void)ThrowMagickException(t->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if ((double)bus < fmt)
        bus = (size_t)fmt;
      fmt = fabs(subtype[std].y1.state - subtype[needle].y1.state);
      if ((double)SSIZE_MAX < fmt) {
        (void)ThrowMagickException(t->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if ((double)bus < fmt)
        bus = (size_t)fmt;
      std++;
    }
  }
  bus = MagickMin(bus / opt, BezierQuantum);
  subtype = (*t->subtype) + t->offset;
  magick_restrict =
      (double *)AcquireQuantumMemory(opt, sizeof(*magick_restrict));
  pirlvl = (PointInfo *)AcquireQuantumMemory(bus, opt * sizeof(*pirlvl));
  if (((double *)NULL == magick_restrict) || ((PointInfo *)NULL == pirlvl)) {
    if ((PointInfo *)NULL != pirlvl)
      pirlvl = (PointInfo *)RelinquishMagickMemory(pirlvl);
    if ((double *)NULL != magick_restrict)
      magick_restrict = (double *)RelinquishMagickMemory(magick_restrict);
    (void)ThrowMagickException(t->exception, GetMagickModule(),
                               ResourceLimitError, "MemoryAllocationFailed",
                               "`%s'", "");
    return (MagickFalse);
  }
  key = bus * opt;
  if (MagickFalse == CheckPrimitiveExtent(t, key + 1)) {
    pirlvl = (PointInfo *)RelinquishMagickMemory(pirlvl);
    magick_restrict = (double *)RelinquishMagickMemory(magick_restrict);
    return (MagickFalse);
  } /*
Compute bezier points.
*/
  b = subtype[opt - 1].y1;
  needle = 0;
  while ((ssize_t)opt > needle) {
    magick_restrict[needle] = Permutate((ssize_t)opt - 1, needle);
    needle++;
  }
  samples_per_pixel = 0.0;
  for (needle = 0; (ssize_t)key > needle; needle++) {
    ldblk = subtype;
    y1.debug = 0.0;
    y1.state = 0.0;
    fmt = pow((double)(1.0 - samples_per_pixel), (double)opt - 1.0);
    std = 0;
    while ((ssize_t)opt > std) {
      y1.debug += fmt * magick_restrict[std] * ldblk->y1.debug;
      y1.state += fmt * magick_restrict[std] * ldblk->y1.state;
      fmt *= samples_per_pixel / (1.0 - samples_per_pixel);
      ldblk++;
      std++;
    }
    pirlvl[needle] = y1;
    samples_per_pixel += 1.0 / key;
  } /*
Bezier curves are just short segmented polys.
*/
  ldblk = subtype;
  needle = 0;
  while ((ssize_t)key > needle) {
    if (MagickFalse == TracePoint(ldblk, pirlvl[needle])) {
      pirlvl = (PointInfo *)RelinquishMagickMemory(pirlvl);
      magick_restrict = (double *)RelinquishMagickMemory(magick_restrict);
      return (MagickFalse);
    }
    ldblk += ldblk->coordinates;
    needle++;
  }
  if (MagickFalse == TracePoint(ldblk, b)) {
    pirlvl = (PointInfo *)RelinquishMagickMemory(pirlvl);
    magick_restrict = (double *)RelinquishMagickMemory(magick_restrict);
    return (MagickFalse);
  }
  ldblk += ldblk->coordinates;
  subtype->coordinates = (size_t)(ldblk - subtype);
  subtype->closed_subpath = MagickFalse;
  for (needle = 0; (ssize_t)subtype->coordinates > needle; needle++) {
    ldblk->primitive = subtype->primitive;
    ldblk--;
  }
  pirlvl = (PointInfo *)RelinquishMagickMemory(pirlvl);
  magick_restrict = (double *)RelinquishMagickMemory(magick_restrict);
  return (MagickTrue);
}