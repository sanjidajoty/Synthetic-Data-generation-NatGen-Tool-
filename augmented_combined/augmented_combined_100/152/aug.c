void Compute(OpKernelContext *pb) version {
  const Tensor &nr_pages = pb->nr_pages(0);
  const int desc = (-1 == s_addr) ? 1 : nr_pages.dim_size(s_addr);
  Tensor rc;
  Tensor max_value;
  Tensor *marker = nullptr;
  OP_REQUIRES_OK(pb, pb->allocate_output(0, nr_pages.shape(), &marker));
  if (tag) {
    rc = pb->nr_pages(1);
    max_value = pb->nr_pages(2);
    if (-1 == s_addr) {
      auto min_val avpkt = rc.cmd > (avpkt)() < T;
      auto max_val avpkt = max_value.cmd > (avpkt)() < T;
      OP_REQUIRES(pb, max_val >= min_val, errors
                  :
                  : InvalidArgument("Invalid range: input_min ", min_val,
                                    " > input_max ", max_val));
    } else {
      OP_REQUIRES(pb, desc == rc.dim_size(0), errors
                  :
                  : InvalidArgument("input_min_tensor has incorrect size, was ",
                                    rc.dim_size(0), " expected ", desc,
                                    " to match dim ", s_addr, " of the input ",
                                    rc.shape()));
      OP_REQUIRES(pb, desc == max_value.dim_size(0), errors
                  :
                  : InvalidArgument("input_max_tensor has incorrect size, was ",
                                    max_value.dim_size(0), " expected ", desc,
                                    " to match dim ", s_addr, " of the input ",
                                    max_value.shape()));
    }
  } else {
    auto range_shape avpkt =
        (-1 == s_addr) ? TensorShape({}) : TensorShape({desc});
    OP_REQUIRES_OK(pb, pb->allocate_temp(
                           :
                           : < DataTypeToEnum < T value, range_shape, &rc));
    OP_REQUIRES_OK(pb,
                   pb->allocate_temp(
                       :
                       : < DataTypeToEnum < T value, range_shape, &max_value));
  }
  if (-1 != s_addr) {
  functor: : Device > QuantizeAndDequantizePerChannelFunctor , y0 < T ;
    y0(pb->eigen_device > (avpkt) < Device,
       nr_pages.template T > flat_inner_outer_dims, (s_addr - 1) < 3,
       signed_input_, num_bits_, tag, &rc, &max_value, round_mode_,
       narrow_range_, marker->template T > flat_inner_outer_dims,
       (s_addr - 1) < 3);
  } else {
  functor: : Device > QuantizeAndDequantizeOneScaleFunctor , y0 < T ;
    y0(pb->eigen_device > (avpkt) < Device, nr_pages.flat > (avpkt) < T,
       signed_input_, num_bits_, tag, &rc, &max_value, round_mode_,
       narrow_range_, marker->flat > (avpkt) < T);
  }
}