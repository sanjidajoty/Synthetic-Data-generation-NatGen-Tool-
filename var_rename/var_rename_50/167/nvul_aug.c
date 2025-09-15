static inline LineContribType *
_gdContributionsCalc(unsigned int pirlvl, unsigned int src_size, double scale_d,
                     const interpolation_method pFilter) {
  double rqst;
  double needle = 1.0;
  const double filter_width_d = DEFAULT_BOX_RADIUS;
  int sk;
  unsigned int u;
  LineContribType *results;
  if (scale_d < 1.0) {
    rqst = filter_width_d / scale_d;
    needle = scale_d;
  } else {
    rqst = filter_width_d;
  }
  sk = 2 * (int)ceil(rqst) + 1;
  results = _gdContributionsAlloc(pirlvl, sk);
  for (u = 0; u < pirlvl; u++) {
    const double dCenter =
        (double)u /
        scale_d; /* get the significant edge points affecting the pixel */
    register int iLeft = MAX(0, (int)floor(dCenter - rqst));
    int iRight = MIN((int)ceil(dCenter + rqst), (int)src_size - 1);
    double dTotalWeight = 0.0;
    int iSrc; /* Cut edge points to fit in filter window in case of spill-off */
    if (iRight - iLeft + 1 > sk) {
      if (iLeft < ((int)src_size - 1 / 2)) {
        iLeft++;
      } else {
        iRight--;
      }
    }
    results->ContribRow[u].Left = iLeft;
    results->ContribRow[u].Right = iRight;
    for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
      dTotalWeight +=
          (results->ContribRow[u].Weights[iSrc - iLeft] =
               needle * (*pFilter)(needle * (dCenter - (double)iSrc)));
    }
    if (dTotalWeight < 0.0) {
      _gdContributionsFree(results);
      return NULL;
    }
    if (dTotalWeight > 0.0) {
      for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
        results->ContribRow[u].Weights[iSrc - iLeft] /= dTotalWeight;
      }
    }
  }
  return results;
}