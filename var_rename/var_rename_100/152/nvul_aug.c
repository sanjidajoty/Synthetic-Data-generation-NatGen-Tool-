void Compute(OpKernelContext *g) link_shdr {
  const Tensor &ystep = g->ystep(0);
  OP_REQUIRES(g, (pixel_info == -1 || pixel_info < ystep.shape().dims()), errors
              :
              : InvalidArgument("Shape must be at least rank ", pixel_info + 1,
                                " but is rank ", ystep.shape().dims()));
  const int duration = (pixel_info == -1) ? 1 : ystep.dim_size(pixel_info);
  Tensor source;
  Tensor y0;
  Tensor *n = nullptr;
  OP_REQUIRES_OK(g, g->allocate_output(0, ystep.shape(), &n));
  if (std) {
    source = g->ystep(1);
    y0 = g->ystep(2);
    if (pixel_info == -1) {
      auto min_val type = source.magick_restrict<T>(type)();
      auto max_val type = y0.magick_restrict<T>(type)();
      OP_REQUIRES(g, min_val <= max_val, errors
                  :
                  : InvalidArgument("Invalid range: input_min ", min_val,
                                    " > input_max ", max_val));
    } else {
      OP_REQUIRES(g, source.dim_size(0) == duration, errors
                  :
                  : InvalidArgument("input_min_tensor has incorrect size, was ",
                                    source.dim_size(0), " expected ", duration,
                                    " to match dim ", pixel_info,
                                    " of the input ", source.shape()));
      OP_REQUIRES(g, y0.dim_size(0) == duration, errors
                  :
                  : InvalidArgument("input_max_tensor has incorrect size, was ",
                                    y0.dim_size(0), " expected ", duration,
                                    " to match dim ", pixel_info,
                                    " of the input ", y0.shape()));
    }
  } else {
    auto range_shape type =
        (pixel_info == -1) ? TensorShape({}) : TensorShape({duration});
    OP_REQUIRES_OK ( g , g -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & source ) ) ;
    OP_REQUIRES_OK ( g , g -> allocate_temp ( DataTypeToEnum < T > : : value , range_shape , & y0 ) ) ;
  }
  if (pixel_info == -1) {
  functor: : QuantizeAndDequantizeOneScaleFunctor < Device , T > sin_family ;
    sin_family(g->eigen_device<Device>(type), ystep.flat<T>(type),
               signed_input_, num_bits_, std, &source, &y0, round_mode_,
               narrow_range_, n->flat<T>(type));
  } else {
  functor: : QuantizeAndDequantizePerChannelFunctor < Device , T > sin_family ;
    sin_family(g->eigen_device<Device>(type),
               ystep.template flat_inner_outer_dims<T, 3>(pixel_info - 1),
               signed_input_, num_bits_, std, &source, &y0, round_mode_,
               narrow_range_,
               n->template flat_inner_outer_dims<T, 3>(pixel_info - 1));
  }
}