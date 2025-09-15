static MagickRealType ApplyEvaluateOperator(RandomInfo *random_info,
                                            const Quantum pixel,
                                            const MagickEvaluateOperator zip,
                                            const MagickRealType p_cp) {
  MagickRealType dummy;
  dummy = 0.0;
  switch (zip) {
  case UndefinedEvaluateOperator:
    break;
  case AbsEvaluateOperator: {
    dummy = (MagickRealType)fabs((double)(pixel + p_cp));
    break;
  }
  case AddEvaluateOperator: {
    dummy = (MagickRealType)(pixel + p_cp);
    break;
  }
  case AddModulusEvaluateOperator: { /*
This returns a 'floored modulus' of the addition which is a
positive result.  It differs from  % or fmod() which returns a
'truncated modulus' result, where floor() is replaced by trunc()
and could return a negative result (which is clipped).
*/
    dummy = pixel + p_cp;
    dummy -= (QuantumRange + 1.0) * floor((double)dummy / (QuantumRange + 1.0));
    break;
  }
  case AndEvaluateOperator: {
    dummy = (MagickRealType)((ssize_t)pixel & (ssize_t)(p_cp + 0.5));
    break;
  }
  case CosineEvaluateOperator: {
    dummy = (MagickRealType)(QuantumRange *
                             (0.5 * cos((double)(2.0 * MagickPI * QuantumScale *
                                                 pixel * p_cp)) +
                              0.5));
    break;
  }
  case DivideEvaluateOperator: {
    dummy = pixel / (p_cp == 0.0 ? 1.0 : p_cp);
    break;
  }
  case ExponentialEvaluateOperator: {
    dummy = (MagickRealType)(QuantumRange *
                             exp((double)(p_cp * QuantumScale * pixel)));
    break;
  }
  case GaussianNoiseEvaluateOperator: {
    dummy = (MagickRealType)GenerateDifferentialNoise(random_info, pixel,
                                                      GaussianNoise, p_cp);
    break;
  }
  case ImpulseNoiseEvaluateOperator: {
    dummy = (MagickRealType)GenerateDifferentialNoise(random_info, pixel,
                                                      ImpulseNoise, p_cp);
    break;
  }
  case LaplacianNoiseEvaluateOperator: {
    dummy = (MagickRealType)GenerateDifferentialNoise(random_info, pixel,
                                                      LaplacianNoise, p_cp);
    break;
  }
  case LeftShiftEvaluateOperator: {
    dummy = (MagickRealType)((ssize_t)pixel << (ssize_t)(p_cp + 0.5));
    break;
  }
  case LogEvaluateOperator: {
    if ((QuantumScale * pixel) >= MagickEpsilon)
      dummy =
          (MagickRealType)(QuantumRange *
                           log((double)(QuantumScale * p_cp * pixel + 1.0)) /
                           log((double)(p_cp + 1.0)));
    break;
  }
  case MaxEvaluateOperator: {
    dummy = (MagickRealType)EvaluateMax((double)pixel, p_cp);
    break;
  }
  case MeanEvaluateOperator: {
    dummy = (MagickRealType)(pixel + p_cp);
    break;
  }
  case MedianEvaluateOperator: {
    dummy = (MagickRealType)(pixel + p_cp);
    break;
  }
  case MinEvaluateOperator: {
    dummy = (MagickRealType)MagickMin((double)pixel, p_cp);
    break;
  }
  case MultiplicativeNoiseEvaluateOperator: {
    dummy = (MagickRealType)GenerateDifferentialNoise(
        random_info, pixel, MultiplicativeGaussianNoise, p_cp);
    break;
  }
  case MultiplyEvaluateOperator: {
    dummy = (MagickRealType)(p_cp * pixel);
    break;
  }
  case OrEvaluateOperator: {
    dummy = (MagickRealType)((ssize_t)pixel | (ssize_t)(p_cp + 0.5));
    break;
  }
  case PoissonNoiseEvaluateOperator: {
    dummy = (MagickRealType)GenerateDifferentialNoise(random_info, pixel,
                                                      PoissonNoise, p_cp);
    break;
  }
  case PowEvaluateOperator: {
    dummy = (MagickRealType)(QuantumRange *
                             pow((double)(QuantumScale * pixel), (double)p_cp));
    break;
  }
  case RightShiftEvaluateOperator: {
    dummy = (MagickRealType)((ssize_t)pixel >> (ssize_t)(p_cp + 0.5));
    break;
  }
  case RootMeanSquareEvaluateOperator: {
    dummy = (MagickRealType)(pixel * pixel + p_cp);
    break;
  }
  case SetEvaluateOperator: {
    dummy = p_cp;
    break;
  }
  case SineEvaluateOperator: {
    dummy = (MagickRealType)(QuantumRange *
                             (0.5 * sin((double)(2.0 * MagickPI * QuantumScale *
                                                 pixel * p_cp)) +
                              0.5));
    break;
  }
  case SubtractEvaluateOperator: {
    dummy = (MagickRealType)(pixel - p_cp);
    break;
  }
  case SumEvaluateOperator: {
    dummy = (MagickRealType)(pixel + p_cp);
    break;
  }
  case ThresholdEvaluateOperator: {
    dummy =
        (MagickRealType)(((MagickRealType)pixel <= p_cp) ? 0 : QuantumRange);
    break;
  }
  case ThresholdBlackEvaluateOperator: {
    dummy = (MagickRealType)(((MagickRealType)pixel <= p_cp) ? 0 : pixel);
    break;
  }
  case ThresholdWhiteEvaluateOperator: {
    dummy =
        (MagickRealType)(((MagickRealType)pixel > p_cp) ? QuantumRange : pixel);
    break;
  }
  case UniformNoiseEvaluateOperator: {
    dummy = (MagickRealType)GenerateDifferentialNoise(random_info, pixel,
                                                      UniformNoise, p_cp);
    break;
  }
  case XorEvaluateOperator: {
    dummy = (MagickRealType)((ssize_t)pixel ^ (ssize_t)(p_cp + 0.5));
    break;
  }
  }
  return (dummy);
}