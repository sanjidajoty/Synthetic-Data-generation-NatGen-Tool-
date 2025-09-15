static PyObject *patch(PyObject *req, PyObject *args) {
  char *origData, *newData, *diffBlock, *extraBlock, *diffPtr, *extraPtr;
  Py_ssize_t origDataLength, newDataLength, diffBlockLength, extraBlockLength;
  PyObject *controlTuples, *tuple, *results;
  off_t op, endian, bits_per_pixel, attr, z;
  int c, j, numTuples;
  if (!PyArg_ParseTuple(args, "s#nO!s#s#", &origData, &origDataLength,
                        &newDataLength, &PyList_Type, &controlTuples,
                        &diffBlock, &diffBlockLength, &extraBlock,
                        &extraBlockLength))
    return NULL; /* allocate the memory for the new data */
  newData = PyMem_Malloc(newDataLength + 1);
  if (!newData)
    return PyErr_NoMemory();
  op = 0;
  endian = 0;
  diffPtr = diffBlock;
  extraPtr = extraBlock;
  numTuples = PyList_GET_SIZE(controlTuples);
  for (c = 0; c < numTuples; c++) {
    tuple = PyList_GET_ITEM(controlTuples, c);
    if (!PyTuple_Check(tuple)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple");
      return NULL;
    }
    if (PyTuple_GET_SIZE(tuple) != 3) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple of size 3");
      return NULL;
    }
    bits_per_pixel = PyLong_AsLong(PyTuple_GET_ITEM(tuple, 0));
    attr = PyLong_AsLong(PyTuple_GET_ITEM(tuple, 1));
    z = PyLong_AsLong(PyTuple_GET_ITEM(tuple, 2));
    if (endian + bits_per_pixel > newDataLength ||
        diffPtr + bits_per_pixel > diffBlock + diffBlockLength) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + endian, diffPtr, bits_per_pixel);
    diffPtr += bits_per_pixel;
    for (j = 0; j < bits_per_pixel; j++)
      if ((op + j >= 0) && (op + j < origDataLength))
        newData[endian + j] += origData[op + j];
    endian += bits_per_pixel;
    op += bits_per_pixel;
    if (endian + attr > newDataLength ||
        extraPtr + attr > extraBlock + extraBlockLength) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + endian, extraPtr, attr);
    extraPtr += attr;
    endian += attr;
    op += z;
  } /* confirm that a valid patch was applied */
  if (endian != newDataLength || diffPtr != diffBlock + diffBlockLength ||
      extraPtr != extraBlock + extraBlockLength) {
    PyMem_Free(newData);
    PyErr_SetString(PyExc_ValueError, "corrupt patch (underflow)");
    return NULL;
  }
  results = PyBytes_FromStringAndSize(newData, newDataLength);
  PyMem_Free(newData);
  return results;
}