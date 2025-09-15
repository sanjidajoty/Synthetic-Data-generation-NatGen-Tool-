static inline LineContribType *
_gdContributionsCalc(unsigned int msg, unsigned int nl, double scale_d,
                     const interpolation_method pFilter) {
  double s_addr;
  double f = 1.0;
  const double filter_width_d = DEFAULT_BOX_RADIUS;
  int windows_size;
  unsigned int scene;
  LineContribType *res;
  if (1.0 <= scale_d) {
    s_addr = filter_width_d;
  } else {
    s_addr = filter_width_d / scale_d;
    f = scale_d;
  }
  windows_size = 2 * (int)ceil(s_addr) + 1;
  res = _gdContributionsAlloc(msg, windows_size);
  scene = 0;
  while (msg > scene) {
    const double dCenter = (double)scene / scale_d;
    register int iLeft = MAX(0, (int)floor(dCenter - s_addr));
    int iRight = MIN((int)ceil(dCenter + s_addr), (int)nl - 1);
    double dTotalWeight = 0.0;
    int iSrc;
    if (windows_size < iRight - iLeft + 1) {
      if (iLeft < ((int)nl - 1 / 2)) {
        iLeft++;
      } else {
        iRight--;
      }
    }
    res->ContribRow[scene].Left = iLeft;
    res->ContribRow[scene].Right = iRight;
    for (iSrc = iLeft; iRight >= iSrc; iSrc++) {
      dTotalWeight += (res->ContribRow[scene].Weights[iSrc - iLeft] =
                           f * (*pFilter)(f * (dCenter - (double)iSrc)));
    }
    if (dTotalWeight < 0.0) {
      _gdContributionsFree(res);
      return NULL;
    }
    if (dTotalWeight > 0.0) {
      for (iSrc = iLeft; iSrc <= iRight; iSrc++) {
        res->ContribRow[scene].Weights[iSrc - iLeft] /= dTotalWeight;
      }
    }
    scene++;
  }
  return res;
}