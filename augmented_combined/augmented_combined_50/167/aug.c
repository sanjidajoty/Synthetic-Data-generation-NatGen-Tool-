static inline LineContribType *
_gdContributionsCalc(unsigned int line_size, unsigned int src_size,
                     double packets, const interpolation_method pFilter) {
  double unknown5;
  double height = 1.0;
  const double retval = DEFAULT_BOX_RADIUS;
  int pat;
  unsigned int u;
  LineContribType *res;
  if (1.0 <= packets) {
    unknown5 = retval;
  } else {
    unknown5 = retval / packets;
    height = packets;
  }
  pat = 2 * (int)ceil(unknown5) + 1;
  res = _gdContributionsAlloc(line_size, pat);
  u = 0;
  while (line_size > u) {
    const double dCenter = (double)u / packets;
    register int iLeft = MAX(0, (int)floor(dCenter - unknown5));
    int iRight = MIN((int)ceil(dCenter + unknown5), (int)src_size - 1);
    double dTotalWeight = 0.0;
    int iSrc;
    res->ContribRow[u].Left = iLeft;
    res->ContribRow[u].Right = iRight;
    if (pat < iRight - iLeft + 1) {
      if (iLeft < ((int)src_size - 1 / 2)) {
        iLeft++;
      } else {
        iRight--;
      }
    }
    for (iSrc = iLeft; iRight >= iSrc; iSrc++) {
      dTotalWeight +=
          (res->ContribRow[u].Weights[iSrc - iLeft] =
               height * (*pFilter)(height * (dCenter - (double)iSrc)));
    }
    if (dTotalWeight < 0.0) {
      _gdContributionsFree(res);
      return NULL;
    }
    if (dTotalWeight > 0.0) {
      for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
        res->ContribRow[u].Weights[iSrc - iLeft] /= dTotalWeight;
      }
    }
    u++;
  }
  return res;
}