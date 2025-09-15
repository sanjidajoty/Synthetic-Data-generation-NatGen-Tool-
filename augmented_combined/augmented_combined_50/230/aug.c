static MagickRealType ApplyEvaluateOperator(RandomInfo *random_info,
                                            const Quantum field,
                                            const MagickEvaluateOperator op,
                                            const MagickRealType maxcount) {
  MagickRealType tiff;
  tiff = 0.0;
  switch (op) {
  case UndefinedEvaluateOperator:
    break;
  case AbsEvaluateOperator: {
    tiff = (MagickRealType)fabs((double)(field + maxcount));
    break;
  }
  case AddEvaluateOperator: {
    tiff = (MagickRealType)(field + maxcount);
    break;
  }
  case AddModulusEvaluateOperator: { /*
This returns a 'floored modulus' of the addition which is a
positive result.  It differs from  % or fmod() which returns a
'truncated modulus' result, where floor() is replaced by trunc()
and could return a negative result (which is clipped).
*/
    tiff = field + maxcount;
    tiff -= (QuantumRange + 1.0) * floor((double)tiff / (QuantumRange + 1.0));
    break;
  }
  case AndEvaluateOperator: {
    tiff = (MagickRealType)((size_t)field & (size_t)(maxcount + 0.5));
    break;
  }
  case CosineEvaluateOperator: {
    tiff = (MagickRealType)(QuantumRange *
                            (0.5 * cos((double)(2.0 * MagickPI * QuantumScale *
                                                field * maxcount)) +
                             0.5));
    break;
  }
  case DivideEvaluateOperator: {
    tiff = field / (0.0 == maxcount ? 1.0 : maxcount);
    break;
  }
  case ExponentialEvaluateOperator: {
    tiff = (MagickRealType)(QuantumRange *
                            exp((double)(maxcount * QuantumScale * field)));
    break;
  }
  case GaussianNoiseEvaluateOperator: {
    tiff = (MagickRealType)GenerateDifferentialNoise(random_info, field,
                                                     GaussianNoise, maxcount);
    break;
  }
  case ImpulseNoiseEvaluateOperator: {
    tiff = (MagickRealType)GenerateDifferentialNoise(random_info, field,
                                                     ImpulseNoise, maxcount);
    break;
  }
  case LaplacianNoiseEvaluateOperator: {
    tiff = (MagickRealType)GenerateDifferentialNoise(random_info, field,
                                                     LaplacianNoise, maxcount);
    break;
  }
  case LeftShiftEvaluateOperator: {
    tiff = (MagickRealType)((size_t)field << (size_t)(maxcount + 0.5));
    break;
  }
  case LogEvaluateOperator: {
    if (MagickEpsilon <= (QuantumScale * field))
      tiff = (MagickRealType)(QuantumRange *
                              log((double)(QuantumScale * maxcount * field +
                                           1.0)) /
                              log((double)(maxcount + 1.0)));
    break;
  }
  case MaxEvaluateOperator: {
    tiff = (MagickRealType)EvaluateMax((double)field, maxcount);
    break;
  }
  case MeanEvaluateOperator: {
    tiff = (MagickRealType)(field + maxcount);
    break;
  }
  case MedianEvaluateOperator: {
    tiff = (MagickRealType)(field + maxcount);
    break;
  }
  case MinEvaluateOperator: {
    tiff = (MagickRealType)MagickMin((double)field, maxcount);
    break;
  }
  case MultiplicativeNoiseEvaluateOperator: {
    tiff = (MagickRealType)GenerateDifferentialNoise(
        random_info, field, MultiplicativeGaussianNoise, maxcount);
    break;
  }
  case MultiplyEvaluateOperator: {
    tiff = (MagickRealType)(maxcount * field);
    break;
  }
  case OrEvaluateOperator: {
    tiff = (MagickRealType)((size_t)field | (size_t)(maxcount + 0.5));
    break;
  }
  case PoissonNoiseEvaluateOperator: {
    tiff = (MagickRealType)GenerateDifferentialNoise(random_info, field,
                                                     PoissonNoise, maxcount);
    break;
  }
  case PowEvaluateOperator: {
    tiff = (MagickRealType)(QuantumRange * pow((double)(QuantumScale * field),
                                               (double)maxcount));
    break;
  }
  case RightShiftEvaluateOperator: {
    tiff = (MagickRealType)((size_t)field >> (size_t)(maxcount + 0.5));
    break;
  }
  case RootMeanSquareEvaluateOperator: {
    tiff = (MagickRealType)(field * field + maxcount);
    break;
  }
  case SetEvaluateOperator: {
    tiff = maxcount;
    break;
  }
  case SineEvaluateOperator: {
    tiff = (MagickRealType)(QuantumRange *
                            (0.5 * sin((double)(2.0 * MagickPI * QuantumScale *
                                                field * maxcount)) +
                             0.5));
    break;
  }
  case SubtractEvaluateOperator: {
    tiff = (MagickRealType)(field - maxcount);
    break;
  }
  case SumEvaluateOperator: {
    tiff = (MagickRealType)(field + maxcount);
    break;
  }
  case ThresholdEvaluateOperator: {
    tiff = (MagickRealType)((maxcount >= (MagickRealType)field) ? 0
                                                                : QuantumRange);
    break;
  }
  case ThresholdBlackEvaluateOperator: {
    tiff = (MagickRealType)(((MagickRealType)field <= maxcount) ? 0 : field);
    break;
  }
  case ThresholdWhiteEvaluateOperator: {
    tiff = (MagickRealType)(((MagickRealType)field > maxcount) ? QuantumRange
                                                               : field);
    break;
  }
  case UniformNoiseEvaluateOperator: {
    tiff = (MagickRealType)GenerateDifferentialNoise(random_info, field,
                                                     UniformNoise, maxcount);
    break;
  }
  case XorEvaluateOperator: {
    tiff = (MagickRealType)((size_t)field ^ (size_t)(maxcount + 0.5));
    break;
  }
  }
  return (tiff);
}