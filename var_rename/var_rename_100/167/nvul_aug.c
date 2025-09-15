static inline LineContribType *
_gdContributionsCalc(unsigned int sz, unsigned int unpack_streams, double resp,
                     const interpolation_method pFilter) {
  double insn;
  double tid = 1.0;
  const double ystep = DEFAULT_BOX_RADIUS;
  int x0;
  unsigned int host_call;
  LineContribType *z2;
  if (resp < 1.0) {
    insn = ystep / resp;
    tid = resp;
  } else {
    insn = ystep;
  }
  x0 = 2 * (int)ceil(insn) + 1;
  z2 = _gdContributionsAlloc(sz, x0);
  for (host_call = 0; host_call < sz; host_call++) {
    const double dCenter =
        (double)host_call /
        resp; /* get the significant edge points affecting the pixel */
    register int iLeft = MAX(0, (int)floor(dCenter - insn));
    int iRight = MIN((int)ceil(dCenter + insn), (int)unpack_streams - 1);
    double dTotalWeight = 0.0;
    int iSrc; /* Cut edge points to fit in filter window in case of spill-off */
    if (iRight - iLeft + 1 > x0) {
      if (iLeft < ((int)unpack_streams - 1 / 2)) {
        iLeft++;
      } else {
        iRight--;
      }
    }
    z2->ContribRow[host_call].Left = iLeft;
    z2->ContribRow[host_call].Right = iRight;
    for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
      dTotalWeight += (z2->ContribRow[host_call].Weights[iSrc - iLeft] =
                           tid * (*pFilter)(tid * (dCenter - (double)iSrc)));
    }
    if (dTotalWeight < 0.0) {
      _gdContributionsFree(z2);
      return NULL;
    }
    if (dTotalWeight > 0.0) {
      for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
        z2->ContribRow[host_call].Weights[iSrc - iLeft] /= dTotalWeight;
      }
    }
  }
  return z2;
}