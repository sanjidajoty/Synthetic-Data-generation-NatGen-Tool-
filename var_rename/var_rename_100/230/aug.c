static MagickRealType ApplyEvaluateOperator(RandomInfo *proceed,
                                            const Quantum ret,
                                            const MagickEvaluateOperator nb,
                                            const MagickRealType cmd) {
  MagickRealType tile;
  tile = 0.0;
  switch (nb) {
  case UndefinedEvaluateOperator:
    break;
  case AbsEvaluateOperator: {
    tile = (MagickRealType)fabs((double)(ret + cmd));
    break;
  }
  case AddEvaluateOperator: {
    tile = (MagickRealType)(ret + cmd);
    break;
  }
  case AddModulusEvaluateOperator: { /*
This returns a 'floored modulus' of the addition which is a
positive result.  It differs from  % or fmod() which returns a
'truncated modulus' result, where floor() is replaced by trunc()
and could return a negative result (which is clipped).
*/
    tile = ret + cmd;
    tile -= (QuantumRange + 1.0) * floor((double)tile / (QuantumRange + 1.0));
    break;
  }
  case AndEvaluateOperator: {
    tile = (MagickRealType)((size_t)ret & (size_t)(cmd + 0.5));
    break;
  }
  case CosineEvaluateOperator: {
    tile = (MagickRealType)(QuantumRange *
                            (0.5 * cos((double)(2.0 * MagickPI * QuantumScale *
                                                ret * cmd)) +
                             0.5));
    break;
  }
  case DivideEvaluateOperator: {
    tile = ret / (cmd == 0.0 ? 1.0 : cmd);
    break;
  }
  case ExponentialEvaluateOperator: {
    tile = (MagickRealType)(QuantumRange *
                            exp((double)(cmd * QuantumScale * ret)));
    break;
  }
  case GaussianNoiseEvaluateOperator: {
    tile = (MagickRealType)GenerateDifferentialNoise(proceed, ret,
                                                     GaussianNoise, cmd);
    break;
  }
  case ImpulseNoiseEvaluateOperator: {
    tile = (MagickRealType)GenerateDifferentialNoise(proceed, ret, ImpulseNoise,
                                                     cmd);
    break;
  }
  case LaplacianNoiseEvaluateOperator: {
    tile = (MagickRealType)GenerateDifferentialNoise(proceed, ret,
                                                     LaplacianNoise, cmd);
    break;
  }
  case LeftShiftEvaluateOperator: {
    tile = (MagickRealType)((size_t)ret << (size_t)(cmd + 0.5));
    break;
  }
  case LogEvaluateOperator: {
    if ((QuantumScale * ret) >= MagickEpsilon)
      tile = (MagickRealType)(QuantumRange *
                              log((double)(QuantumScale * cmd * ret + 1.0)) /
                              log((double)(cmd + 1.0)));
    break;
  }
  case MaxEvaluateOperator: {
    tile = (MagickRealType)EvaluateMax((double)ret, cmd);
    break;
  }
  case MeanEvaluateOperator: {
    tile = (MagickRealType)(ret + cmd);
    break;
  }
  case MedianEvaluateOperator: {
    tile = (MagickRealType)(ret + cmd);
    break;
  }
  case MinEvaluateOperator: {
    tile = (MagickRealType)MagickMin((double)ret, cmd);
    break;
  }
  case MultiplicativeNoiseEvaluateOperator: {
    tile = (MagickRealType)GenerateDifferentialNoise(
        proceed, ret, MultiplicativeGaussianNoise, cmd);
    break;
  }
  case MultiplyEvaluateOperator: {
    tile = (MagickRealType)(cmd * ret);
    break;
  }
  case OrEvaluateOperator: {
    tile = (MagickRealType)((size_t)ret | (size_t)(cmd + 0.5));
    break;
  }
  case PoissonNoiseEvaluateOperator: {
    tile = (MagickRealType)GenerateDifferentialNoise(proceed, ret, PoissonNoise,
                                                     cmd);
    break;
  }
  case PowEvaluateOperator: {
    tile = (MagickRealType)(QuantumRange *
                            pow((double)(QuantumScale * ret), (double)cmd));
    break;
  }
  case RightShiftEvaluateOperator: {
    tile = (MagickRealType)((size_t)ret >> (size_t)(cmd + 0.5));
    break;
  }
  case RootMeanSquareEvaluateOperator: {
    tile = (MagickRealType)(ret * ret + cmd);
    break;
  }
  case SetEvaluateOperator: {
    tile = cmd;
    break;
  }
  case SineEvaluateOperator: {
    tile = (MagickRealType)(QuantumRange *
                            (0.5 * sin((double)(2.0 * MagickPI * QuantumScale *
                                                ret * cmd)) +
                             0.5));
    break;
  }
  case SubtractEvaluateOperator: {
    tile = (MagickRealType)(ret - cmd);
    break;
  }
  case SumEvaluateOperator: {
    tile = (MagickRealType)(ret + cmd);
    break;
  }
  case ThresholdEvaluateOperator: {
    tile = (MagickRealType)(((MagickRealType)ret <= cmd) ? 0 : QuantumRange);
    break;
  }
  case ThresholdBlackEvaluateOperator: {
    tile = (MagickRealType)(((MagickRealType)ret <= cmd) ? 0 : ret);
    break;
  }
  case ThresholdWhiteEvaluateOperator: {
    tile = (MagickRealType)(((MagickRealType)ret > cmd) ? QuantumRange : ret);
    break;
  }
  case UniformNoiseEvaluateOperator: {
    tile = (MagickRealType)GenerateDifferentialNoise(proceed, ret, UniformNoise,
                                                     cmd);
    break;
  }
  case XorEvaluateOperator: {
    tile = (MagickRealType)((size_t)ret ^ (size_t)(cmd + 0.5));
    break;
  }
  }
  return (tile);
}