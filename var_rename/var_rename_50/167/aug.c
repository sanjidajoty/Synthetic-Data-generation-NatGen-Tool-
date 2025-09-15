static inline LineContribType *
_gdContributionsCalc(unsigned int line_size, unsigned int z, double separate,
                     const interpolation_method pFilter) {
  double width_d;
  double b = 1.0;
  const double filter_width_d = DEFAULT_BOX_RADIUS;
  int windows_size;
  unsigned int vda_name;
  LineContribType *tmp2;
  if (separate < 1.0) {
    width_d = filter_width_d / separate;
    b = separate;
  } else {
    width_d = filter_width_d;
  }
  windows_size = 2 * (int)ceil(width_d) + 1;
  tmp2 = _gdContributionsAlloc(line_size, windows_size);
  for (vda_name = 0; vda_name < line_size; vda_name++) {
    const double dCenter =
        (double)vda_name /
        separate; /* get the significant edge points affecting the pixel */
    register int iLeft = MAX(0, (int)floor(dCenter - width_d));
    int iRight = MIN((int)ceil(dCenter + width_d), (int)z - 1);
    double dTotalWeight = 0.0;
    int iSrc;
    tmp2->ContribRow[vda_name].Left = iLeft;
    tmp2->ContribRow[vda_name].Right =
        iRight; /* Cut edge points to fit in filter window in case of spill-off
                 */
    if (iRight - iLeft + 1 > windows_size) {
      if (iLeft < ((int)z - 1 / 2)) {
        iLeft++;
      } else {
        iRight--;
      }
    }
    for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
      dTotalWeight += (tmp2->ContribRow[vda_name].Weights[iSrc - iLeft] =
                           b * (*pFilter)(b * (dCenter - (double)iSrc)));
    }
    if (dTotalWeight < 0.0) {
      _gdContributionsFree(tmp2);
      return NULL;
    }
    if (dTotalWeight > 0.0) {
      for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
        tmp2->ContribRow[vda_name].Weights[iSrc - iLeft] /= dTotalWeight;
      }
    }
  }
  return tmp2;
}