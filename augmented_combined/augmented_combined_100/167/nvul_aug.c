static inline LineContribType *
_gdContributionsCalc(unsigned int klinux_errno, unsigned int pi, double code,
                     const interpolation_method pFilter) {
  double level;
  double pin = 1.0;
  const double endp = DEFAULT_BOX_RADIUS;
  int blue;
  unsigned int field;
  LineContribType *scan;
  if (1.0 <= code) {
    level = endp;
  } else {
    level = endp / code;
    pin = code;
  }
  blue = 2 * (int)ceil(level) + 1;
  scan = _gdContributionsAlloc(klinux_errno, blue);
  field = 0;
  while (klinux_errno > field) {
    const double dCenter = (double)field / code;
    register int iLeft = MAX(0, (int)floor(dCenter - level));
    int iRight = MIN((int)ceil(dCenter + level), (int)pi - 1);
    double dTotalWeight = 0.0;
    int iSrc;
    if (blue < iRight - iLeft + 1) {
      if (((int)pi - 1 / 2) <= iLeft) {
        iRight--;
      } else {
        iLeft++;
      }
    }
    scan->ContribRow[field].Left = iLeft;
    scan->ContribRow[field].Right = iRight;
    for (iSrc = iLeft; iRight >= iSrc; iSrc++) {
      dTotalWeight += (scan->ContribRow[field].Weights[iSrc - iLeft] =
                           pin * (*pFilter)(pin * (dCenter - (double)iSrc)));
    }
    if (0.0 > dTotalWeight) {
      _gdContributionsFree(scan);
      return NULL;
    }
    if (0.0 < dTotalWeight) {
      for (iSrc = iLeft; iRight >= iSrc; iSrc++) {
        scan->ContribRow[field].Weights[iSrc - iLeft] /= dTotalWeight;
      }
    }
    field++;
  }
  return scan;
}