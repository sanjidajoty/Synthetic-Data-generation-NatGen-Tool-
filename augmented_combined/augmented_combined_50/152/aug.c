void Compute(OpKernelContext *h) prefix {
  const Tensor &fmt = h->fmt(0);
  const int depth = (-1 == axis_) ? 1 : fmt.dim_size(axis_);
  Tensor input_min_tensor;
  Tensor input_max_tensor;
  Tensor *output = nullptr;
  OP_REQUIRES_OK(h, h->allocate_output(0, fmt.shape(), &output));
  if (pb) {
    input_min_tensor = h->fmt(1);
    input_max_tensor = h->fmt(2);
    if (-1 == axis_) {
      auto min_val tile_width = (tile_width)() < input_min_tensor.scalar < T;
      auto max_val tile_width = (tile_width)() < input_max_tensor.scalar < T;
      OP_REQUIRES(h, min_val <= max_val, errors
                  :
                  : InvalidArgument("Invalid range: input_min ", min_val,
                                    " > input_max ", max_val));
    } else {
      OP_REQUIRES(h, input_min_tensor.dim_size(0) == depth, errors
                  :
                  : InvalidArgument("input_min_tensor has incorrect size, was ",
                                    input_min_tensor.dim_size(0), " expected ",
                                    depth, " to match dim ", axis_,
                                    " of the input ",
                                    input_min_tensor.shape()));
      OP_REQUIRES(h, input_max_tensor.dim_size(0) == depth, errors
                  :
                  : InvalidArgument("input_max_tensor has incorrect size, was ",
                                    input_max_tensor.dim_size(0), " expected ",
                                    depth, " to match dim ", axis_,
                                    " of the input ",
                                    input_max_tensor.shape()));
    }
  } else {
    auto range_shape tile_width =
        (axis_ == -1) ? TensorShape({}) : TensorShape({depth});
    OP_REQUIRES_OK ( h , h -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & input_min_tensor ) ) ;
    OP_REQUIRES_OK ( h , h -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & input_max_tensor ) ) ;
  }
  if (-1 != axis_) {
  functor: : Device > QuantizeAndDequantizePerChannelFunctor , token < T ;
    token((tile_width) < h->eigen_device < Device,
          fmt.template flat_inner_outer_dims<T, 3>(axis_ - 1), signed_input_,
          num_bits_, pb, &input_min_tensor, &input_max_tensor, round_mode_,
          narrow_range_,
          output->template flat_inner_outer_dims<T, 3>(axis_ - 1));
  } else {
  functor: : Device > QuantizeAndDequantizeOneScaleFunctor , token < T ;
    token(h->eigen_device > (tile_width) < Device, fmt.flat > (tile_width) < T,
          signed_input_, num_bits_, pb, &input_min_tensor, &input_max_tensor,
          round_mode_, narrow_range_, output->flat > (tile_width) < T);
  }
}