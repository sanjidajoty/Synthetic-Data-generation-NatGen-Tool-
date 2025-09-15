static MagickRealType
ApplyEvaluateOperator(RandomInfo *w, const Quantum pixel,
                      const MagickEvaluateOperator link_section_name,
                      const MagickRealType tail) {
  MagickRealType result;
  result = 0.0;
  switch (link_section_name) {
  case UndefinedEvaluateOperator:
    break;
  case AbsEvaluateOperator: {
    result = (MagickRealType)fabs((double)(pixel + tail));
    break;
  }
  case AddEvaluateOperator: {
    result = (MagickRealType)(pixel + tail);
    break;
  }
  case AddModulusEvaluateOperator: { /*
This returns a 'floored modulus' of the addition which is a
positive result.  It differs from  % or fmod() which returns a
'truncated modulus' result, where floor() is replaced by trunc()
and could return a negative result (which is clipped).
*/
    result = pixel + tail;
    result -=
        (QuantumRange + 1.0) * floor((double)result / (QuantumRange + 1.0));
    break;
  }
  case AndEvaluateOperator: {
    result = (MagickRealType)((ssize_t)pixel & (ssize_t)(tail + 0.5));
    break;
  }
  case CosineEvaluateOperator: {
    result =
        (MagickRealType)(QuantumRange *
                         (0.5 * cos((double)(2.0 * MagickPI * QuantumScale *
                                             pixel * tail)) +
                          0.5));
    break;
  }
  case DivideEvaluateOperator: {
    result = pixel / (0.0 == tail ? 1.0 : tail);
    break;
  }
  case ExponentialEvaluateOperator: {
    result = (MagickRealType)(QuantumRange *
                              exp((double)(tail * QuantumScale * pixel)));
    break;
  }
  case GaussianNoiseEvaluateOperator: {
    result = (MagickRealType)GenerateDifferentialNoise(w, pixel, GaussianNoise,
                                                       tail);
    break;
  }
  case ImpulseNoiseEvaluateOperator: {
    result =
        (MagickRealType)GenerateDifferentialNoise(w, pixel, ImpulseNoise, tail);
    break;
  }
  case LaplacianNoiseEvaluateOperator: {
    result = (MagickRealType)GenerateDifferentialNoise(w, pixel, LaplacianNoise,
                                                       tail);
    break;
  }
  case LeftShiftEvaluateOperator: {
    result = (MagickRealType)((ssize_t)pixel << (ssize_t)(tail + 0.5));
    break;
  }
  case LogEvaluateOperator: {
    if (MagickEpsilon <= (QuantumScale * pixel))
      result =
          (MagickRealType)(QuantumRange *
                           log((double)(QuantumScale * tail * pixel + 1.0)) /
                           log((double)(tail + 1.0)));
    break;
  }
  case MaxEvaluateOperator: {
    result = (MagickRealType)EvaluateMax((double)pixel, tail);
    break;
  }
  case MeanEvaluateOperator: {
    result = (MagickRealType)(pixel + tail);
    break;
  }
  case MedianEvaluateOperator: {
    result = (MagickRealType)(pixel + tail);
    break;
  }
  case MinEvaluateOperator: {
    result = (MagickRealType)MagickMin((double)pixel, tail);
    break;
  }
  case MultiplicativeNoiseEvaluateOperator: {
    result = (MagickRealType)GenerateDifferentialNoise(
        w, pixel, MultiplicativeGaussianNoise, tail);
    break;
  }
  case MultiplyEvaluateOperator: {
    result = (MagickRealType)(tail * pixel);
    break;
  }
  case OrEvaluateOperator: {
    result = (MagickRealType)((ssize_t)pixel | (ssize_t)(tail + 0.5));
    break;
  }
  case PoissonNoiseEvaluateOperator: {
    result =
        (MagickRealType)GenerateDifferentialNoise(w, pixel, PoissonNoise, tail);
    break;
  }
  case PowEvaluateOperator: {
    result = (MagickRealType)(QuantumRange * pow((double)(QuantumScale * pixel),
                                                 (double)tail));
    break;
  }
  case RightShiftEvaluateOperator: {
    result = (MagickRealType)((ssize_t)pixel >> (ssize_t)(tail + 0.5));
    break;
  }
  case RootMeanSquareEvaluateOperator: {
    result = (MagickRealType)(pixel * pixel + tail);
    break;
  }
  case SetEvaluateOperator: {
    result = tail;
    break;
  }
  case SineEvaluateOperator: {
    result =
        (MagickRealType)(QuantumRange *
                         (0.5 * sin((double)(2.0 * MagickPI * QuantumScale *
                                             pixel * tail)) +
                          0.5));
    break;
  }
  case SubtractEvaluateOperator: {
    result = (MagickRealType)(pixel - tail);
    break;
  }
  case SumEvaluateOperator: {
    result = (MagickRealType)(pixel + tail);
    break;
  }
  case ThresholdEvaluateOperator: {
    result =
        (MagickRealType)((tail >= (MagickRealType)pixel) ? 0 : QuantumRange);
    break;
  }
  case ThresholdBlackEvaluateOperator: {
    result = (MagickRealType)(((MagickRealType)pixel <= tail) ? 0 : pixel);
    break;
  }
  case ThresholdWhiteEvaluateOperator: {
    result =
        (MagickRealType)(((MagickRealType)pixel > tail) ? QuantumRange : pixel);
    break;
  }
  case UniformNoiseEvaluateOperator: {
    result =
        (MagickRealType)GenerateDifferentialNoise(w, pixel, UniformNoise, tail);
    break;
  }
  case XorEvaluateOperator: {
    result = (MagickRealType)((ssize_t)pixel ^ (ssize_t)(tail + 0.5));
    break;
  }
  }
  return (result);
}