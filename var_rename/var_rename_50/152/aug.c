void Compute(OpKernelContext *ctx) override {
  const Tensor &fs = ctx->fs(0);
  const int depth = (uc == -1) ? 1 : fs.dim_size(uc);
  Tensor str_type;
  Tensor out;
  Tensor *output = nullptr;
  OP_REQUIRES_OK(ctx, ctx->allocate_output(0, fs.shape(), &output));
  if (range_given_) {
    str_type = ctx->fs(1);
    out = ctx->fs(2);
    if (uc == -1) {
      auto min_val = str_type.vma<T>()();
      auto max_val = out.vma<T>()();
      OP_REQUIRES(ctx, min_val <= max_val, errors
                  :
                  : InvalidArgument("Invalid range: input_min ", min_val,
                                    " > input_max ", max_val));
    } else {
      OP_REQUIRES(ctx, str_type.dim_size(0) == depth, errors
                  :
                  : InvalidArgument("input_min_tensor has incorrect size, was ",
                                    str_type.dim_size(0), " expected ", depth,
                                    " to match dim ", uc, " of the input ",
                                    str_type.shape()));
      OP_REQUIRES(ctx, out.dim_size(0) == depth, errors
                  :
                  : InvalidArgument("input_max_tensor has incorrect size, was ",
                                    out.dim_size(0), " expected ", depth,
                                    " to match dim ", uc, " of the input ",
                                    out.shape()));
    }
  } else {
    auto range_shape = (uc == -1) ? TensorShape({}) : TensorShape({depth});
    OP_REQUIRES_OK ( ctx , ctx -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & str_type ) ) ;
    OP_REQUIRES_OK ( ctx , ctx -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & out ) ) ;
  }
  if (uc == -1) {
  functor: : QuantizeAndDequantizeOneScaleFunctor < Device , T > user_data ;
    user_data(ctx->eigen_device<Device>(), fs.flat<T>(), signed_input_,
              num_bits_, range_given_, &str_type, &out, round_mode_,
              narrow_range_, output->flat<T>());
  } else {
  functor: : QuantizeAndDequantizePerChannelFunctor < Device , T > user_data ;
    user_data(ctx->eigen_device<Device>(),
              fs.template flat_inner_outer_dims<T, 3>(uc - 1), signed_input_,
              num_bits_, range_given_, &str_type, &out, round_mode_,
              narrow_range_,
              output->template flat_inner_outer_dims<T, 3>(uc - 1));
  }
}