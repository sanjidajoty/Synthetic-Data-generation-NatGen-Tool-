static MagickRealType ApplyEvaluateOperator(RandomInfo *types_size,
                                            const Quantum n,
                                            const MagickEvaluateOperator op,
                                            const MagickRealType option) {
  MagickRealType result;
  result = 0.0;
  switch (op) {
  case UndefinedEvaluateOperator:
    break;
  case AbsEvaluateOperator: {
    result = (MagickRealType)fabs((double)(n + option));
    break;
  }
  case AddEvaluateOperator: {
    result = (MagickRealType)(n + option);
    break;
  }
  case AddModulusEvaluateOperator: { /*
This returns a 'floored modulus' of the addition which is a
positive result.  It differs from  % or fmod() which returns a
'truncated modulus' result, where floor() is replaced by trunc()
and could return a negative result (which is clipped).
*/
    result = n + option;
    result -=
        (QuantumRange + 1.0) * floor((double)result / (QuantumRange + 1.0));
    break;
  }
  case AndEvaluateOperator: {
    result = (MagickRealType)((size_t)n & (size_t)(option + 0.5));
    break;
  }
  case CosineEvaluateOperator: {
    result = (MagickRealType)(QuantumRange *
                              (0.5 * cos((double)(2.0 * MagickPI *
                                                  QuantumScale * n * option)) +
                               0.5));
    break;
  }
  case DivideEvaluateOperator: {
    result = n / (option == 0.0 ? 1.0 : option);
    break;
  }
  case ExponentialEvaluateOperator: {
    result = (MagickRealType)(QuantumRange *
                              exp((double)(option * QuantumScale * n)));
    break;
  }
  case GaussianNoiseEvaluateOperator: {
    result = (MagickRealType)GenerateDifferentialNoise(types_size, n,
                                                       GaussianNoise, option);
    break;
  }
  case ImpulseNoiseEvaluateOperator: {
    result = (MagickRealType)GenerateDifferentialNoise(types_size, n,
                                                       ImpulseNoise, option);
    break;
  }
  case LaplacianNoiseEvaluateOperator: {
    result = (MagickRealType)GenerateDifferentialNoise(types_size, n,
                                                       LaplacianNoise, option);
    break;
  }
  case LeftShiftEvaluateOperator: {
    result = (MagickRealType)((size_t)n << (size_t)(option + 0.5));
    break;
  }
  case LogEvaluateOperator: {
    if ((QuantumScale * n) >= MagickEpsilon)
      result = (MagickRealType)(QuantumRange *
                                log((double)(QuantumScale * option * n + 1.0)) /
                                log((double)(option + 1.0)));
    break;
  }
  case MaxEvaluateOperator: {
    result = (MagickRealType)EvaluateMax((double)n, option);
    break;
  }
  case MeanEvaluateOperator: {
    result = (MagickRealType)(n + option);
    break;
  }
  case MedianEvaluateOperator: {
    result = (MagickRealType)(n + option);
    break;
  }
  case MinEvaluateOperator: {
    result = (MagickRealType)MagickMin((double)n, option);
    break;
  }
  case MultiplicativeNoiseEvaluateOperator: {
    result = (MagickRealType)GenerateDifferentialNoise(
        types_size, n, MultiplicativeGaussianNoise, option);
    break;
  }
  case MultiplyEvaluateOperator: {
    result = (MagickRealType)(option * n);
    break;
  }
  case OrEvaluateOperator: {
    result = (MagickRealType)((size_t)n | (size_t)(option + 0.5));
    break;
  }
  case PoissonNoiseEvaluateOperator: {
    result = (MagickRealType)GenerateDifferentialNoise(types_size, n,
                                                       PoissonNoise, option);
    break;
  }
  case PowEvaluateOperator: {
    result = (MagickRealType)(QuantumRange *
                              pow((double)(QuantumScale * n), (double)option));
    break;
  }
  case RightShiftEvaluateOperator: {
    result = (MagickRealType)((size_t)n >> (size_t)(option + 0.5));
    break;
  }
  case RootMeanSquareEvaluateOperator: {
    result = (MagickRealType)(n * n + option);
    break;
  }
  case SetEvaluateOperator: {
    result = option;
    break;
  }
  case SineEvaluateOperator: {
    result = (MagickRealType)(QuantumRange *
                              (0.5 * sin((double)(2.0 * MagickPI *
                                                  QuantumScale * n * option)) +
                               0.5));
    break;
  }
  case SubtractEvaluateOperator: {
    result = (MagickRealType)(n - option);
    break;
  }
  case SumEvaluateOperator: {
    result = (MagickRealType)(n + option);
    break;
  }
  case ThresholdEvaluateOperator: {
    result = (MagickRealType)(((MagickRealType)n <= option) ? 0 : QuantumRange);
    break;
  }
  case ThresholdBlackEvaluateOperator: {
    result = (MagickRealType)(((MagickRealType)n <= option) ? 0 : n);
    break;
  }
  case ThresholdWhiteEvaluateOperator: {
    result = (MagickRealType)(((MagickRealType)n > option) ? QuantumRange : n);
    break;
  }
  case UniformNoiseEvaluateOperator: {
    result = (MagickRealType)GenerateDifferentialNoise(types_size, n,
                                                       UniformNoise, option);
    break;
  }
  case XorEvaluateOperator: {
    result = (MagickRealType)((size_t)n ^ (size_t)(option + 0.5));
    break;
  }
  }
  return (result);
}