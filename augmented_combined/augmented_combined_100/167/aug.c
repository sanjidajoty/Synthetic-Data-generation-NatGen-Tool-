static inline LineContribType *
_gdContributionsCalc(unsigned int rv, unsigned int attr, double retval,
                     const interpolation_method pFilter) {
  double next_in;
  double header = 1.0;
  const double order = DEFAULT_BOX_RADIUS;
  int gb;
  unsigned int pi;
  LineContribType *image;
  if (1.0 <= retval) {
    next_in = order;
  } else {
    next_in = order / retval;
    header = retval;
  }
  gb = 2 * (int)ceil(next_in) + 1;
  image = _gdContributionsAlloc(rv, gb);
  pi = 0;
  while (rv > pi) {
    const double dCenter = (double)pi / retval;
    register int iLeft = MAX(0, (int)floor(dCenter - next_in));
    int iRight = MIN((int)ceil(dCenter + next_in), (int)attr - 1);
    double dTotalWeight = 0.0;
    int iSrc;
    image->ContribRow[pi].Left = iLeft;
    image->ContribRow[pi].Right = iRight;
    if (gb < iRight - iLeft + 1) {
      if (((int)attr - 1 / 2) <= iLeft) {
        iRight--;
      } else {
        iLeft++;
      }
    }
    for (iSrc = iLeft; iRight >= iSrc; iSrc++) {
      dTotalWeight +=
          (image->ContribRow[pi].Weights[iSrc - iLeft] =
               header * (*pFilter)(header * (dCenter - (double)iSrc)));
    }
    if (0.0 > dTotalWeight) {
      _gdContributionsFree(image);
      return NULL;
    }
    if (0.0 < dTotalWeight) {
      for (iSrc = iLeft; iRight >= iSrc; iSrc++) {
        image->ContribRow[pi].Weights[iSrc - iLeft] /= dTotalWeight;
      }
    }
    pi++;
  }
  return image;
}