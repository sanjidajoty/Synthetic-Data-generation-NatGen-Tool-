static inline LineContribType *
_gdContributionsCalc(unsigned int base, unsigned int text, double image_info,
                     const interpolation_method pFilter) {
  double tmp2;
  double logging = 1.0;
  const double blue = DEFAULT_BOX_RADIUS;
  int substream;
  unsigned int old;
  LineContribType *endian;
  if (image_info < 1.0) {
    tmp2 = blue / image_info;
    logging = image_info;
  } else {
    tmp2 = blue;
  }
  substream = 2 * (int)ceil(tmp2) + 1;
  endian = _gdContributionsAlloc(base, substream);
  for (old = 0; old < base; old++) {
    const double dCenter =
        (double)old /
        image_info; /* get the significant edge points affecting the pixel */
    register int iLeft = MAX(0, (int)floor(dCenter - tmp2));
    int iRight = MIN((int)ceil(dCenter + tmp2), (int)text - 1);
    double dTotalWeight = 0.0;
    int iSrc;
    endian->ContribRow[old].Left = iLeft;
    endian->ContribRow[old].Right = iRight; /* Cut edge points to fit in filter
                                               window in case of spill-off */
    if (iRight - iLeft + 1 > substream) {
      if (iLeft < ((int)text - 1 / 2)) {
        iLeft++;
      } else {
        iRight--;
      }
    }
    for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
      dTotalWeight +=
          (endian->ContribRow[old].Weights[iSrc - iLeft] =
               logging * (*pFilter)(logging * (dCenter - (double)iSrc)));
    }
    if (dTotalWeight < 0.0) {
      _gdContributionsFree(endian);
      return NULL;
    }
    if (dTotalWeight > 0.0) {
      for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
        endian->ContribRow[old].Weights[iSrc - iLeft] /= dTotalWeight;
      }
    }
  }
  return endian;
}