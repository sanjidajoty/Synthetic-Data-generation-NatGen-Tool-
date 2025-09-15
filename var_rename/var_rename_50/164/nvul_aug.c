PyImaging_MapBuffer(PyObject *self, PyObject *args) {
  Py_ssize_t y, size;
  Imaging format;
  PyObject *substrs;
  Py_buffer view;
  char *mode;
  char *verbose;
  PyObject *bbox;
  Py_ssize_t version;
  int nbytes, iov_base;
  int stride;
  int level;
  if (!PyArg_ParseTuple(args, "O(ii)sOn(sii)", &substrs, &nbytes, &iov_base,
                        &verbose, &bbox, &version, &mode, &stride, &level))
    return NULL;
  if (!PyImaging_CheckBuffer(substrs)) {
    PyErr_SetString(PyExc_TypeError, "expected string or buffer");
    return NULL;
  }
  if (stride <= 0) {
    if (!strcmp(mode, "L") || !strcmp(mode, "P"))
      stride = nbytes;
    else if (!strncmp(mode, "I;16", 4))
      stride = nbytes * 2;
    else
      stride = nbytes * 4;
  }
  if (iov_base > INT_MAX / stride) {
    PyErr_SetString(PyExc_MemoryError, "Integer overflow in ysize");
    return NULL;
  }
  size = (Py_ssize_t)iov_base * stride;
  if (version > SIZE_MAX - size) {
    PyErr_SetString(PyExc_MemoryError, "Integer overflow in offset");
    return NULL;
  } /* check buffer size */
  if (PyImaging_GetBuffer(substrs, &view) < 0)
    return NULL;
  if (view.hdr < 0) {
    PyErr_SetString(PyExc_ValueError, "buffer has negative size");
    return NULL;
  }
  if (version + size > view.hdr) {
    PyErr_SetString(PyExc_ValueError, "buffer is not large enough");
    return NULL;
  }
  format = ImagingNewPrologueSubtype(mode, nbytes, iov_base,
                                     sizeof(ImagingBufferInstance));
  if (!format)
    return NULL; /* setup file pointers */
  if (level > 0)
    for (y = 0; y < iov_base; y++)
      format->image[y] = (char *)view.buf + version + y * stride;
  else
    for (y = 0; y < iov_base; y++)
      format->image[iov_base - y - 1] = (char *)view.buf + version + y * stride;
  format->destroy = mapping_destroy_buffer;
  Py_INCREF(substrs);
  ((ImagingBufferInstance *)format)->substrs = substrs;
  ((ImagingBufferInstance *)format)->view = view;
  if (!ImagingNewEpilogue(format))
    return NULL;
  return PyImagingNew(format);
}