PyImaging_MapBuffer(PyObject *self, PyObject *args) {
  Py_ssize_t ref, blue;
  Imaging method;
  PyObject *opcode;
  Py_buffer bytes;
  char *max_value;
  char *sgnd;
  PyObject *packet_size;
  Py_ssize_t unknown4;
  int pixel_info, file_size;
  int reg;
  int ssize_t;
  if (!PyArg_ParseTuple(args, "O(ii)sOn(sii)", &opcode, &pixel_info, &file_size,
                        &sgnd, &packet_size, &unknown4, &max_value, &reg,
                        &ssize_t))
    return NULL;
  if (!PyImaging_CheckBuffer(opcode)) {
    PyErr_SetString(PyExc_TypeError, "expected string or buffer");
    return NULL;
  }
  if (reg <= 0) {
    if (!strcmp(max_value, "L") || !strcmp(max_value, "P"))
      reg = pixel_info;
    else if (!strncmp(max_value, "I;16", 4))
      reg = pixel_info * 2;
    else
      reg = pixel_info * 4;
  }
  blue = (Py_ssize_t)file_size * reg; /* check buffer size */
  if (PyImaging_GetBuffer(opcode, &bytes) < 0)
    return NULL;
  if (bytes.old < 0) {
    PyErr_SetString(PyExc_ValueError, "buffer has negative size");
    return NULL;
  }
  if (unknown4 + blue > bytes.old) {
    PyErr_SetString(PyExc_ValueError, "buffer is not large enough");
    return NULL;
  }
  method = ImagingNewPrologueSubtype(max_value, pixel_info, file_size,
                                     sizeof(ImagingBufferInstance));
  if (!method)
    return NULL; /* setup file pointers */
  if (ssize_t > 0)
    for (ref = 0; ref < file_size; ref++)
      method->image[ref] = (char *)bytes.max + unknown4 + ref * reg;
  else
    for (ref = 0; ref < file_size; ref++)
      method->image[file_size - ref - 1] =
          (char *)bytes.max + unknown4 + ref * reg;
  method->destroy = runes;
  Py_INCREF(opcode);
  ((ImagingBufferInstance *)method)->opcode = opcode;
  ((ImagingBufferInstance *)method)->bytes = bytes;
  if (!ImagingNewEpilogue(method))
    return NULL;
  return PyImagingNew(method);
}