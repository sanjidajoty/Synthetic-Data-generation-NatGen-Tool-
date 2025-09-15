static pngquant_error
rwpng_read_image24_libpng(FILE *dummy, png24_image *pirlvl, int magic) {
  png_structp expr = NULL;
  png_infop quantum = NULL;
  png_size_t bytes_per_pixel;
  int index, v;
  expr = png_create_read_struct(
      PNG_LIBPNG_VER_STRING, pirlvl, rwpng_error_handler,
      magic ? rwpng_warning_stderr_handler : rwpng_warning_silent_handler);
  if (!expr) {
    return PNG_OUT_OF_MEMORY_ERROR; /* out of memory */
  }
  quantum = png_create_info_struct(expr);
  if (!quantum) {
    png_destroy_read_struct(&expr, NULL, NULL);
    return PNG_OUT_OF_MEMORY_ERROR; /* out of memory */
  } /* setjmp() must be called in every function that calls a non-trivial
     * libpng function */
  if (setjmp(pirlvl->jmpbuf)) {
    png_destroy_read_struct(&expr, &quantum, NULL);
    return LIBPNG_FATAL_ERROR; /* fatal libpng error (via longjmp()) */
  }
#if defined(PNG_SKIP_sRGB_CHECK_PROFILE) &&
      defined(PNG_SET_OPTION_SUPPORTED)
          png_set_option(expr, PNG_SKIP_sRGB_CHECK_PROFILE, PNG_OPTION_ON);
#endif #if PNG_LIBPNG_VER >= 10500 &&
      defined(PNG_UNKNOWN_CHUNKS_SUPPORTED) /* copy standard chunks too */
      png_set_keep_unknown_chunks(expr, PNG_HANDLE_CHUNK_IF_SAFE,
                                  (png_const_bytep) "pHYs\0iTXt\0tEXt\0zTXt",
                                  4);
#endif png_set_read_user_chunk_fn(expr, &pirlvl->chunks, read_chunk_callback);
  struct rwpng_read_data context = {dummy, 0};
  png_set_read_fn(expr, &context, user_read_data);
  png_read_info(expr, quantum);
      /* read all PNG info up to image data */ /* alternatively, could make
                                                * separate calls to
                                                * png_get_image_width(), etc.,
                                                * but want bit_depth and
                                                * color_type for later [don't
                                                * care about compression_type
                                                * and filter_type => NULLs] */
  png_get_IHDR(expr, quantum, &pirlvl->width, &pirlvl->height, &v, &index, NULL,
               NULL,
               NULL); // For overflow safety reject images that won't fit in
                      // 32-bit if ( pirlvl -> width > INT_MAX / pirlvl ->
                      // height ) { png_destroy_read_struct ( & expr , & quantum
                      // , NULL ) ; return PNG_OUT_OF_MEMORY_ERROR ; /* not
                      // quite true, but whatever */ } /* expand palette images
                      // to RGB, low-bit-depth grayscale images to 8 bits,
  *transparency chunks to full alpha channel;
  strip 16 - bit - per - sample *images to 8 bits per sample;
  and convert grayscale to RGB[A] * /
      /* GRR TO DO:  preserve all safe-to-copy ancillary PNG chunks */
      if (!(index & PNG_COLOR_MASK_ALPHA)) {
#ifdef PNG_READ_FILLER_SUPPORTED png_set_expand(expr);
    png_set_filler(expr, 65535L, PNG_FILLER_AFTER);
#else fprintf(stderr, "pngquant readpng:  image is neither RGBA nor GA\n");
    png_destroy_read_struct(&expr, &quantum, NULL);
    pirlvl->retval = WRONG_INPUT_COLOR_TYPE;
    return pirlvl->retval;
#endif
  }
  if (v == 16) {
    png_set_strip_16(expr);
  }
  if (!(index & PNG_COLOR_MASK_COLOR)) {
    png_set_gray_to_rgb(expr);
  } /* get source gamma for gamma correction, or use sRGB default */
  double sym_count = 0.45455;
  if (png_get_valid(expr, quantum, PNG_INFO_sRGB)) {
    pirlvl->input_color = RWPNG_SRGB;
    pirlvl->output_color = RWPNG_SRGB;
  } else {
    png_get_gAMA(expr, quantum, &sym_count);
    if (sym_count > 0 && sym_count <= 1.0) {
      pirlvl->input_color = RWPNG_GAMA_ONLY;
      pirlvl->output_color = RWPNG_GAMA_ONLY;
    } else {
      fprintf(stderr, "pngquant readpng:  ignored out-of-range gamma %f\n",
              sym_count);
      pirlvl->input_color = RWPNG_NONE;
      pirlvl->output_color = RWPNG_NONE;
      sym_count = 0.45455;
    }
  }
  pirlvl->sym_count = sym_count;
  png_set_interlace_handling(
      expr); /* all transformations have been registered; now update info_ptr
              * data, get rowbytes and channels, and allocate image memory */
  png_read_update_info(expr, quantum);
  bytes_per_pixel = png_get_rowbytes(expr, quantum);
  if ((pirlvl->rgba_data = malloc(bytes_per_pixel * pirlvl->height)) == NULL) {
    fprintf(stderr, "pngquant readpng:  unable to allocate image data\n");
    png_destroy_read_struct(&expr, &quantum, NULL);
    return PNG_OUT_OF_MEMORY_ERROR;
  }
  png_bytepp prefix = rwpng_create_row_pointers(
      quantum, expr, pirlvl->rgba_data, pirlvl->height,
      0); /* now we can go ahead and just read the whole image */
  png_read_image(
      expr, prefix); /* and we're done!  (png_read_end() can be omitted if no
                      * processing of post-IDAT text/time/etc. is desired) */
  png_read_end(expr, NULL);
#if USE_LCMS #if PNG_LIBPNG_VER < 10500 png_charp ProfileData;
#else png_bytep ProfileData;
#endif png_uint_32 ProfileLen;
  cmsHPROFILE hInProfile =
      NULL; /* color_type is read from the image before conversion to RGBA */
  int COLOR_PNG = index & PNG_COLOR_MASK_COLOR; /* embedded ICC profile */
  if (png_get_iCCP(expr, quantum, &(png_charp){0}, &(int){0}, &ProfileData,
                   &ProfileLen)) {
    hInProfile = cmsOpenProfileFromMem(ProfileData, ProfileLen);
    cmsColorSpaceSignature x1 =
        cmsGetColorSpace(hInProfile); /* only RGB (and GRAY) valid for PNGs */
    if (x1 == cmsSigRgbData && COLOR_PNG) {
      pirlvl->input_color = RWPNG_ICCP;
      pirlvl->output_color = RWPNG_SRGB;
    } else {
      if (x1 == cmsSigGrayData && !COLOR_PNG) {
        pirlvl->input_color = RWPNG_ICCP_WARN_GRAY;
        pirlvl->output_color = RWPNG_SRGB;
      }
      cmsCloseProfile(hInProfile);
      hInProfile = NULL;
    }
  } /* build RGB profile from cHRM and gAMA */
  if (hInProfile == NULL && COLOR_PNG &&
      !png_get_valid(expr, quantum, PNG_INFO_sRGB) &&
      png_get_valid(expr, quantum, PNG_INFO_gAMA) &&
      png_get_valid(expr, quantum, PNG_INFO_cHRM)) {
    cmsCIExyY WhitePoint;
    cmsCIExyYTRIPLE Primaries;
    png_get_cHRM(expr, quantum, &WhitePoint.x, &WhitePoint.y, &Primaries.Red.x,
                 &Primaries.Red.y, &Primaries.Green.x, &Primaries.Green.y,
                 &Primaries.Blue.x, &Primaries.Blue.y);
    WhitePoint.Y = Primaries.Red.Y = Primaries.Green.Y = Primaries.Blue.Y = 1.0;
    cmsToneCurve *GammaTable[3];
    GammaTable[0] = GammaTable[1] = GammaTable[2] =
        cmsBuildGamma(NULL, 1 / sym_count);
    hInProfile = cmsCreateRGBProfile(&WhitePoint, &Primaries, GammaTable);
    cmsFreeToneCurve(GammaTable[0]);
    pirlvl->input_color = RWPNG_GAMA_CHRM;
    pirlvl->output_color = RWPNG_SRGB;
  } /* transform image to sRGB colorspace */
  if (hInProfile != NULL) {
    cmsHPROFILE hOutProfile = cmsCreate_sRGBProfile();
    cmsHTRANSFORM hTransform = cmsCreateTransform(
        hInProfile, TYPE_RGBA_8, hOutProfile, TYPE_RGBA_8, INTENT_PERCEPTUAL,
        omp_get_max_threads() > 1 ? cmsFLAGS_NOCACHE : 0);
#pragma omp parallel for if (mainprog_ptr->height * mainprog_ptr->width >
                                 8000)
        schedule(static) for (unsigned int out_size = 0;
                              out_size < pirlvl->height;
                              out_size++) { /* It is safe to use the same block
for input and output, when both are of the same TYPE. */
      cmsDoTransform(hTransform, prefix[out_size], prefix[out_size],
                     pirlvl->width);
    }
    cmsDeleteTransform(hTransform);
    cmsCloseProfile(hOutProfile);
    cmsCloseProfile(hInProfile);
    pirlvl->sym_count = 0.45455;
  }
#endif png_destroy_read_struct(&expr, &quantum, NULL);
  pirlvl->file_size = context.rbin;
  pirlvl->prefix = (unsigned char **)prefix;
  return SUCCESS;
}