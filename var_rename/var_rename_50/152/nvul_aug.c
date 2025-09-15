void Compute(OpKernelContext *link_section_name) p_cp {
  const Tensor &methods = link_section_name->methods(0);
  OP_REQUIRES(link_section_name,
              (axis_ == -1 || axis_ < methods.shape().dims()), errors
              :
              : InvalidArgument("Shape must be at least rank ", axis_ + 1,
                                " but is rank ", methods.shape().dims()));
  const int depth = (axis_ == -1) ? 1 : methods.dim_size(axis_);
  Tensor input_min_tensor;
  Tensor input_max_tensor;
  Tensor *output = nullptr;
  OP_REQUIRES_OK(link_section_name, link_section_name->allocate_output(
                                        0, methods.shape(), &output));
  if (out_len) {
    input_min_tensor = link_section_name->methods(1);
    input_max_tensor = link_section_name->methods(2);
    if (axis_ == -1) {
      auto min_val sb = input_min_tensor.scalar<T>(sb)();
      auto max_val sb = input_max_tensor.scalar<T>(sb)();
      OP_REQUIRES(link_section_name, min_val <= max_val, errors
                  :
                  : InvalidArgument("Invalid range: input_min ", min_val,
                                    " > input_max ", max_val));
    } else {
      OP_REQUIRES(
          link_section_name, input_min_tensor.dim_size(0) == depth, errors
          :
          : InvalidArgument("input_min_tensor has incorrect size, was ",
                            input_min_tensor.dim_size(0), " expected ", depth,
                            " to match dim ", axis_, " of the input ",
                            input_min_tensor.shape()));
      OP_REQUIRES(
          link_section_name, input_max_tensor.dim_size(0) == depth, errors
          :
          : InvalidArgument("input_max_tensor has incorrect size, was ",
                            input_max_tensor.dim_size(0), " expected ", depth,
                            " to match dim ", axis_, " of the input ",
                            input_max_tensor.shape()));
    }
  } else {
    auto range_shape sb =
        (axis_ == -1) ? TensorShape({}) : TensorShape({depth});
    OP_REQUIRES_OK ( link_section_name , link_section_name -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & input_min_tensor ) ) ;
    OP_REQUIRES_OK ( link_section_name , link_section_name -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & input_max_tensor ) ) ;
  }
  if (axis_ == -1) {
  functor: : QuantizeAndDequantizeOneScaleFunctor < Device , T > dir ;
    dir(link_section_name->eigen_device<Device>(sb), methods.flat<T>(sb),
        signed_input_, num_bits_, out_len, &input_min_tensor, &input_max_tensor,
        round_mode_, narrow_range_, output->flat<T>(sb));
  } else {
  functor: : QuantizeAndDequantizePerChannelFunctor < Device , T > dir ;
    dir(link_section_name->eigen_device<Device>(sb),
        methods.template flat_inner_outer_dims<T, 3>(axis_ - 1), signed_input_,
        num_bits_, out_len, &input_min_tensor, &input_max_tensor, round_mode_,
        narrow_range_, output->template flat_inner_outer_dims<T, 3>(axis_ - 1));
  }
}