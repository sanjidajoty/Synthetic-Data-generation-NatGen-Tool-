static MagickRealType ApplyEvaluateOperator(RandomInfo *pdev,
                                            const Quantum next_out,
                                            const MagickEvaluateOperator j,
                                            const MagickRealType t) {
  MagickRealType pat;
  pat = 0.0;
  switch (j) {
  case UndefinedEvaluateOperator:
    break;
  case AbsEvaluateOperator: {
    pat = (MagickRealType)fabs((double)(next_out + t));
    break;
  }
  case AddEvaluateOperator: {
    pat = (MagickRealType)(next_out + t);
    break;
  }
  case AddModulusEvaluateOperator: { /*
This returns a 'floored modulus' of the addition which is a
positive result.  It differs from  % or fmod() which returns a
'truncated modulus' result, where floor() is replaced by trunc()
and could return a negative result (which is clipped).
*/
    pat = next_out + t;
    pat -= (QuantumRange + 1.0) * floor((double)pat / (QuantumRange + 1.0));
    break;
  }
  case AndEvaluateOperator: {
    pat = (MagickRealType)((ssize_t)next_out & (ssize_t)(t + 0.5));
    break;
  }
  case CosineEvaluateOperator: {
    pat = (MagickRealType)(QuantumRange *
                           (0.5 * cos((double)(2.0 * MagickPI * QuantumScale *
                                               next_out * t)) +
                            0.5));
    break;
  }
  case DivideEvaluateOperator: {
    pat = next_out / (0.0 == t ? 1.0 : t);
    break;
  }
  case ExponentialEvaluateOperator: {
    pat = (MagickRealType)(QuantumRange *
                           exp((double)(t * QuantumScale * next_out)));
    break;
  }
  case GaussianNoiseEvaluateOperator: {
    pat = (MagickRealType)GenerateDifferentialNoise(pdev, next_out,
                                                    GaussianNoise, t);
    break;
  }
  case ImpulseNoiseEvaluateOperator: {
    pat = (MagickRealType)GenerateDifferentialNoise(pdev, next_out,
                                                    ImpulseNoise, t);
    break;
  }
  case LaplacianNoiseEvaluateOperator: {
    pat = (MagickRealType)GenerateDifferentialNoise(pdev, next_out,
                                                    LaplacianNoise, t);
    break;
  }
  case LeftShiftEvaluateOperator: {
    pat = (MagickRealType)((ssize_t)next_out << (ssize_t)(t + 0.5));
    break;
  }
  case LogEvaluateOperator: {
    if (MagickEpsilon <= (QuantumScale * next_out))
      pat = (MagickRealType)(QuantumRange *
                             log((double)(QuantumScale * t * next_out + 1.0)) /
                             log((double)(t + 1.0)));
    break;
  }
  case MaxEvaluateOperator: {
    pat = (MagickRealType)EvaluateMax((double)next_out, t);
    break;
  }
  case MeanEvaluateOperator: {
    pat = (MagickRealType)(next_out + t);
    break;
  }
  case MedianEvaluateOperator: {
    pat = (MagickRealType)(next_out + t);
    break;
  }
  case MinEvaluateOperator: {
    pat = (MagickRealType)MagickMin((double)next_out, t);
    break;
  }
  case MultiplicativeNoiseEvaluateOperator: {
    pat = (MagickRealType)GenerateDifferentialNoise(
        pdev, next_out, MultiplicativeGaussianNoise, t);
    break;
  }
  case MultiplyEvaluateOperator: {
    pat = (MagickRealType)(t * next_out);
    break;
  }
  case OrEvaluateOperator: {
    pat = (MagickRealType)((ssize_t)next_out | (ssize_t)(t + 0.5));
    break;
  }
  case PoissonNoiseEvaluateOperator: {
    pat = (MagickRealType)GenerateDifferentialNoise(pdev, next_out,
                                                    PoissonNoise, t);
    break;
  }
  case PowEvaluateOperator: {
    pat = (MagickRealType)(QuantumRange *
                           pow((double)(QuantumScale * next_out), (double)t));
    break;
  }
  case RightShiftEvaluateOperator: {
    pat = (MagickRealType)((ssize_t)next_out >> (ssize_t)(t + 0.5));
    break;
  }
  case RootMeanSquareEvaluateOperator: {
    pat = (MagickRealType)(next_out * next_out + t);
    break;
  }
  case SetEvaluateOperator: {
    pat = t;
    break;
  }
  case SineEvaluateOperator: {
    pat = (MagickRealType)(QuantumRange *
                           (0.5 * sin((double)(2.0 * MagickPI * QuantumScale *
                                               next_out * t)) +
                            0.5));
    break;
  }
  case SubtractEvaluateOperator: {
    pat = (MagickRealType)(next_out - t);
    break;
  }
  case SumEvaluateOperator: {
    pat = (MagickRealType)(next_out + t);
    break;
  }
  case ThresholdEvaluateOperator: {
    pat = (MagickRealType)((t >= (MagickRealType)next_out) ? 0 : QuantumRange);
    break;
  }
  case ThresholdBlackEvaluateOperator: {
    pat = (MagickRealType)((t >= (MagickRealType)next_out) ? 0 : next_out);
    break;
  }
  case ThresholdWhiteEvaluateOperator: {
    pat = (MagickRealType)((t < (MagickRealType)next_out) ? QuantumRange
                                                          : next_out);
    break;
  }
  case UniformNoiseEvaluateOperator: {
    pat = (MagickRealType)GenerateDifferentialNoise(pdev, next_out,
                                                    UniformNoise, t);
    break;
  }
  case XorEvaluateOperator: {
    pat = (MagickRealType)((ssize_t)next_out ^ (ssize_t)(t + 0.5));
    break;
  }
  }
  return (pat);
}