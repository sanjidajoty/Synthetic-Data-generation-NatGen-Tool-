static MagickRealType
ApplyEvaluateOperator(RandomInfo *ts, const Quantum ic,
                      const MagickEvaluateOperator filename,
                      const MagickRealType a) {
  MagickRealType sockfd;
  sockfd = 0.0;
  switch (filename) {
  case UndefinedEvaluateOperator:
    break;
  case AbsEvaluateOperator: {
    sockfd = (MagickRealType)fabs((double)(ic + a));
    break;
  }
  case AddEvaluateOperator: {
    sockfd = (MagickRealType)(ic + a);
    break;
  }
  case AddModulusEvaluateOperator: { /*
This returns a 'floored modulus' of the addition which is a
positive result.  It differs from  % or fmod() which returns a
'truncated modulus' result, where floor() is replaced by trunc()
and could return a negative result (which is clipped).
*/
    sockfd = ic + a;
    sockfd -=
        (QuantumRange + 1.0) * floor((double)sockfd / (QuantumRange + 1.0));
    break;
  }
  case AndEvaluateOperator: {
    sockfd = (MagickRealType)((ssize_t)ic & (ssize_t)(a + 0.5));
    break;
  }
  case CosineEvaluateOperator: {
    sockfd = (MagickRealType)(QuantumRange *
                              (0.5 * cos((double)(2.0 * MagickPI *
                                                  QuantumScale * ic * a)) +
                               0.5));
    break;
  }
  case DivideEvaluateOperator: {
    sockfd = ic / (a == 0.0 ? 1.0 : a);
    break;
  }
  case ExponentialEvaluateOperator: {
    sockfd =
        (MagickRealType)(QuantumRange * exp((double)(a * QuantumScale * ic)));
    break;
  }
  case GaussianNoiseEvaluateOperator: {
    sockfd =
        (MagickRealType)GenerateDifferentialNoise(ts, ic, GaussianNoise, a);
    break;
  }
  case ImpulseNoiseEvaluateOperator: {
    sockfd = (MagickRealType)GenerateDifferentialNoise(ts, ic, ImpulseNoise, a);
    break;
  }
  case LaplacianNoiseEvaluateOperator: {
    sockfd =
        (MagickRealType)GenerateDifferentialNoise(ts, ic, LaplacianNoise, a);
    break;
  }
  case LeftShiftEvaluateOperator: {
    sockfd = (MagickRealType)((ssize_t)ic << (ssize_t)(a + 0.5));
    break;
  }
  case LogEvaluateOperator: {
    if ((QuantumScale * ic) >= MagickEpsilon)
      sockfd = (MagickRealType)(QuantumRange *
                                log((double)(QuantumScale * a * ic + 1.0)) /
                                log((double)(a + 1.0)));
    break;
  }
  case MaxEvaluateOperator: {
    sockfd = (MagickRealType)EvaluateMax((double)ic, a);
    break;
  }
  case MeanEvaluateOperator: {
    sockfd = (MagickRealType)(ic + a);
    break;
  }
  case MedianEvaluateOperator: {
    sockfd = (MagickRealType)(ic + a);
    break;
  }
  case MinEvaluateOperator: {
    sockfd = (MagickRealType)MagickMin((double)ic, a);
    break;
  }
  case MultiplicativeNoiseEvaluateOperator: {
    sockfd = (MagickRealType)GenerateDifferentialNoise(
        ts, ic, MultiplicativeGaussianNoise, a);
    break;
  }
  case MultiplyEvaluateOperator: {
    sockfd = (MagickRealType)(a * ic);
    break;
  }
  case OrEvaluateOperator: {
    sockfd = (MagickRealType)((ssize_t)ic | (ssize_t)(a + 0.5));
    break;
  }
  case PoissonNoiseEvaluateOperator: {
    sockfd = (MagickRealType)GenerateDifferentialNoise(ts, ic, PoissonNoise, a);
    break;
  }
  case PowEvaluateOperator: {
    sockfd = (MagickRealType)(QuantumRange *
                              pow((double)(QuantumScale * ic), (double)a));
    break;
  }
  case RightShiftEvaluateOperator: {
    sockfd = (MagickRealType)((ssize_t)ic >> (ssize_t)(a + 0.5));
    break;
  }
  case RootMeanSquareEvaluateOperator: {
    sockfd = (MagickRealType)(ic * ic + a);
    break;
  }
  case SetEvaluateOperator: {
    sockfd = a;
    break;
  }
  case SineEvaluateOperator: {
    sockfd = (MagickRealType)(QuantumRange *
                              (0.5 * sin((double)(2.0 * MagickPI *
                                                  QuantumScale * ic * a)) +
                               0.5));
    break;
  }
  case SubtractEvaluateOperator: {
    sockfd = (MagickRealType)(ic - a);
    break;
  }
  case SumEvaluateOperator: {
    sockfd = (MagickRealType)(ic + a);
    break;
  }
  case ThresholdEvaluateOperator: {
    sockfd = (MagickRealType)(((MagickRealType)ic <= a) ? 0 : QuantumRange);
    break;
  }
  case ThresholdBlackEvaluateOperator: {
    sockfd = (MagickRealType)(((MagickRealType)ic <= a) ? 0 : ic);
    break;
  }
  case ThresholdWhiteEvaluateOperator: {
    sockfd = (MagickRealType)(((MagickRealType)ic > a) ? QuantumRange : ic);
    break;
  }
  case UniformNoiseEvaluateOperator: {
    sockfd = (MagickRealType)GenerateDifferentialNoise(ts, ic, UniformNoise, a);
    break;
  }
  case XorEvaluateOperator: {
    sockfd = (MagickRealType)((ssize_t)ic ^ (ssize_t)(a + 0.5));
    break;
  }
  }
  return (sockfd);
}