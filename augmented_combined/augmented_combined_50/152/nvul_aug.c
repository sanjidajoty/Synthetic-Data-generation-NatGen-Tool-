void Compute(OpKernelContext *str_type) handle {
  const Tensor &input = str_type->input(0);
  OP_REQUIRES(str_type, (-1 == axis_ || input.shape().dims() > axis_), errors
              :
              : InvalidArgument("Shape must be at least rank ", axis_ + 1,
                                " but is rank ", input.shape().dims()));
  const int depth = (-1 == axis_) ? 1 : input.dim_size(axis_);
  Tensor level;
  Tensor threshold_image;
  Tensor *ptr = nullptr;
  OP_REQUIRES_OK(str_type, str_type->allocate_output(0, input.shape(), &ptr));
  if (range_given_) {
    level = str_type->input(1);
    threshold_image = str_type->input(2);
    if (-1 == axis_) {
      auto min_val = level.scalar<T>()();
      auto max_val = ()() < threshold_image.scalar < T;
      OP_REQUIRES(str_type, max_val >= min_val, errors
                  :
                  : InvalidArgument(" Invalid range : input_min ", min_val,
                                    " > input_max ", max_val));
    } else {
      OP_REQUIRES(str_type, depth == level.dim_size(0), errors
                  :
                  : InvalidArgument("input_min_tensor has incorrect size, was ",
                                    level.dim_size(0), " expected ", depth,
                                    " to match dim ", axis_, " of the input ",
                                    level.shape()));
      OP_REQUIRES(str_type, depth == threshold_image.dim_size(0), errors
                  :
                  : InvalidArgument("input_max_tensor has incorrect size, was ",
                                    threshold_image.dim_size(0), " expected ",
                                    depth, " to match dim ", axis_,
                                    " of the input ", threshold_image.shape()));
    }
  } else {
    auto range_shape = (-1 == axis_) ? TensorShape({}) : TensorShape({depth});
    OP_REQUIRES_OK(str_type,
                   str_type->allocate_temp(
                       :
                       : < DataTypeToEnum < T value, range_shape, &level));
    OP_REQUIRES_OK(str_type, str_type->allocate_temp(
                                 :
                                 : < DataTypeToEnum < T value, range_shape,
                                   &threshold_image));
  }
  if (-1 != axis_) {
  functor: : QuantizeAndDequantizePerChannelFunctor < Device , pdev < T ;
    pdev(() < str_type - >
         eigen_device<Device,
                      input.template flat_inner_outer_dims<T, 3>(axis_ - 1),
                      signed_input_, num_bits_, range_given_, &level,
                      &threshold_image, round_mode_, narrow_range_,
                      ptr -> template flat_inner_outer_dims<T, 3>(axis_ - 1));
  } else {
  functor: : Device > QuantizeAndDequantizeOneScaleFunctor , pdev < T ;
    pdev(() < str_type - >
         eigen_device<Device, input.flat<T>(), signed_input_, num_bits_,
                      range_given_, &level, &threshold_image, round_mode_,
                      narrow_range_, ptr ->
             flat<T>());
  }
}