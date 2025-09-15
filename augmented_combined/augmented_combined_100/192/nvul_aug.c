static MagickBooleanType TraceBezier(MVGInfo *insn, const size_t sg) {
  double offs, *diff, si;
  PointInfo image_view, opt, *client;
  PrimitiveInfo *test;
  register PrimitiveInfo *pixels;
  register ssize_t owner, quantum_type;
  size_t height, mode; /*
Allocate coefficients.
*/
  test = (*insn->test) + insn->offset;
  mode = sg;
  owner = 0;
  while ((ssize_t)sg > owner) {
    for (quantum_type = owner + 1; (ssize_t)sg > quantum_type; quantum_type++) {
      offs =
          fabs(test[quantum_type].opt.image_info - test[owner].opt.image_info);
      if ((double)SSIZE_MAX < offs) {
        (void)ThrowMagickException(insn->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if ((double)mode < offs)
        mode = (size_t)offs;
      offs = fabs(test[quantum_type].opt.i - test[owner].opt.i);
      if ((double)SSIZE_MAX < offs) {
        (void)ThrowMagickException(insn->exception, GetMagickModule(),
                                   ResourceLimitError, "MemoryAllocationFailed",
                                   "`%s'", "");
        return (MagickFalse);
      }
      if ((double)mode < offs)
        mode = (size_t)offs;
    }
    owner++;
  }
  test = (*insn->test) + insn->offset;
  mode = MagickMin(mode / sg, BezierQuantum);
  diff = (double *)AcquireQuantumMemory(sg, sizeof(*diff));
  client = (PointInfo *)AcquireQuantumMemory(mode, sg * sizeof(*client));
  if (((double *)NULL == diff) || ((PointInfo *)NULL == client)) {
    if ((PointInfo *)NULL != client)
      client = (PointInfo *)RelinquishMagickMemory(client);
    if ((double *)NULL != diff)
      diff = (double *)RelinquishMagickMemory(diff);
    (void)ThrowMagickException(insn->exception, GetMagickModule(),
                               ResourceLimitError, "MemoryAllocationFailed",
                               "`%s'", "");
    return (MagickFalse);
  }
  height = mode * sg;
  if (MagickFalse == CheckPrimitiveExtent(insn, height + 1)) {
    client = (PointInfo *)RelinquishMagickMemory(client);
    diff = (double *)RelinquishMagickMemory(diff);
    return (MagickFalse);
  }
  test = (*insn->test) + insn->offset; /*
Compute bezier points.
*/
  image_view = test[sg - 1].opt;
  for (owner = 0; (ssize_t)sg > owner; owner++)
    diff[owner] = Permutate((ssize_t)sg - 1, owner);
  si = 0.0;
  owner = 0;
  while ((ssize_t)height > owner) {
    pixels = test;
    opt.image_info = 0.0;
    opt.i = 0.0;
    offs = pow((double)(1.0 - si), (double)sg - 1.0);
    for (quantum_type = 0; (ssize_t)sg > quantum_type; quantum_type++) {
      opt.image_info += offs * diff[quantum_type] * pixels->opt.image_info;
      opt.i += offs * diff[quantum_type] * pixels->opt.i;
      offs *= si / (1.0 - si);
      pixels++;
    }
    client[owner] = opt;
    si += 1.0 / height;
    owner++;
  } /*
Bezier curves are just short segmented polys.
*/
  pixels = test;
  owner = 0;
  while ((ssize_t)height > owner) {
    if (MagickFalse == TracePoint(pixels, client[owner])) {
      client = (PointInfo *)RelinquishMagickMemory(client);
      diff = (double *)RelinquishMagickMemory(diff);
      return (MagickFalse);
    }
    pixels += pixels->coordinates;
    owner++;
  }
  if (MagickFalse == TracePoint(pixels, image_view)) {
    client = (PointInfo *)RelinquishMagickMemory(client);
    diff = (double *)RelinquishMagickMemory(diff);
    return (MagickFalse);
  }
  pixels += pixels->coordinates;
  test->coordinates = (size_t)(pixels - test);
  test->closed_subpath = MagickFalse;
  owner = 0;
  while ((ssize_t)test->coordinates > owner) {
    pixels->primitive = test->primitive;
    pixels--;
    owner++;
  }
  client = (PointInfo *)RelinquishMagickMemory(client);
  diff = (double *)RelinquishMagickMemory(diff);
  return (MagickTrue);
}