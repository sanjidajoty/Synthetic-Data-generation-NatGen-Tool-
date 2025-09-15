static MagickRealType
ApplyEvaluateOperator(RandomInfo *row, const Quantum prchind,
                      const MagickEvaluateOperator file_size,
                      const MagickRealType in) {
  MagickRealType col;
  col = 0.0;
  switch (file_size) {
  case UndefinedEvaluateOperator:
    break;
  case AbsEvaluateOperator: {
    col = (MagickRealType)fabs((double)(prchind + in));
    break;
  }
  case AddEvaluateOperator: {
    col = (MagickRealType)(prchind + in);
    break;
  }
  case AddModulusEvaluateOperator: { /*
This returns a 'floored modulus' of the addition which is a
positive result.  It differs from  % or fmod() which returns a
'truncated modulus' result, where floor() is replaced by trunc()
and could return a negative result (which is clipped).
*/
    col = prchind + in;
    col -= (QuantumRange + 1.0) * floor((double)col / (QuantumRange + 1.0));
    break;
  }
  case AndEvaluateOperator: {
    col = (MagickRealType)((size_t)prchind & (size_t)(in + 0.5));
    break;
  }
  case CosineEvaluateOperator: {
    col = (MagickRealType)(QuantumRange *
                           (0.5 * cos((double)(2.0 * MagickPI * QuantumScale *
                                               prchind * in)) +
                            0.5));
    break;
  }
  case DivideEvaluateOperator: {
    col = prchind / (0.0 == in ? 1.0 : in);
    break;
  }
  case ExponentialEvaluateOperator: {
    col = (MagickRealType)(QuantumRange *
                           exp((double)(in * QuantumScale * prchind)));
    break;
  }
  case GaussianNoiseEvaluateOperator: {
    col = (MagickRealType)GenerateDifferentialNoise(row, prchind, GaussianNoise,
                                                    in);
    break;
  }
  case ImpulseNoiseEvaluateOperator: {
    col = (MagickRealType)GenerateDifferentialNoise(row, prchind, ImpulseNoise,
                                                    in);
    break;
  }
  case LaplacianNoiseEvaluateOperator: {
    col = (MagickRealType)GenerateDifferentialNoise(row, prchind,
                                                    LaplacianNoise, in);
    break;
  }
  case LeftShiftEvaluateOperator: {
    col = (MagickRealType)((size_t)prchind << (size_t)(in + 0.5));
    break;
  }
  case LogEvaluateOperator: {
    if (MagickEpsilon <= (QuantumScale * prchind))
      col = (MagickRealType)(QuantumRange *
                             log((double)(QuantumScale * in * prchind + 1.0)) /
                             log((double)(in + 1.0)));
    break;
  }
  case MaxEvaluateOperator: {
    col = (MagickRealType)EvaluateMax((double)prchind, in);
    break;
  }
  case MeanEvaluateOperator: {
    col = (MagickRealType)(prchind + in);
    break;
  }
  case MedianEvaluateOperator: {
    col = (MagickRealType)(prchind + in);
    break;
  }
  case MinEvaluateOperator: {
    col = (MagickRealType)MagickMin((double)prchind, in);
    break;
  }
  case MultiplicativeNoiseEvaluateOperator: {
    col = (MagickRealType)GenerateDifferentialNoise(
        row, prchind, MultiplicativeGaussianNoise, in);
    break;
  }
  case MultiplyEvaluateOperator: {
    col = (MagickRealType)(in * prchind);
    break;
  }
  case OrEvaluateOperator: {
    col = (MagickRealType)((size_t)prchind | (size_t)(in + 0.5));
    break;
  }
  case PoissonNoiseEvaluateOperator: {
    col = (MagickRealType)GenerateDifferentialNoise(row, prchind, PoissonNoise,
                                                    in);
    break;
  }
  case PowEvaluateOperator: {
    col = (MagickRealType)(QuantumRange *
                           pow((double)(QuantumScale * prchind), (double)in));
    break;
  }
  case RightShiftEvaluateOperator: {
    col = (MagickRealType)((size_t)prchind >> (size_t)(in + 0.5));
    break;
  }
  case RootMeanSquareEvaluateOperator: {
    col = (MagickRealType)(prchind * prchind + in);
    break;
  }
  case SetEvaluateOperator: {
    col = in;
    break;
  }
  case SineEvaluateOperator: {
    col = (MagickRealType)(QuantumRange *
                           (0.5 * sin((double)(2.0 * MagickPI * QuantumScale *
                                               prchind * in)) +
                            0.5));
    break;
  }
  case SubtractEvaluateOperator: {
    col = (MagickRealType)(prchind - in);
    break;
  }
  case SumEvaluateOperator: {
    col = (MagickRealType)(prchind + in);
    break;
  }
  case ThresholdEvaluateOperator: {
    col = (MagickRealType)((in >= (MagickRealType)prchind) ? 0 : QuantumRange);
    break;
  }
  case ThresholdBlackEvaluateOperator: {
    col = (MagickRealType)((in >= (MagickRealType)prchind) ? 0 : prchind);
    break;
  }
  case ThresholdWhiteEvaluateOperator: {
    col = (MagickRealType)((in < (MagickRealType)prchind) ? QuantumRange
                                                          : prchind);
    break;
  }
  case UniformNoiseEvaluateOperator: {
    col = (MagickRealType)GenerateDifferentialNoise(row, prchind, UniformNoise,
                                                    in);
    break;
  }
  case XorEvaluateOperator: {
    col = (MagickRealType)((size_t)prchind ^ (size_t)(in + 0.5));
    break;
  }
  }
  return (col);
}