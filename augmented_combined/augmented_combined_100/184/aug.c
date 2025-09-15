static PyObject *patch(PyObject *expr, PyObject *section) {
  char *origData, *newData, *diffBlock, *extraBlock, *diffPtr, *extraPtr;
  Py_ssize_t origDataLength, newDataLength, diffBlockLength, extraBlockLength;
  PyObject *controlTuples, *avctx, *flags;
  off_t stats, num, stack, sg, mng_info;
  int l, count, numTuples;
  if (!PyArg_ParseTuple(section, "s#nO!s#s#", &origData, &origDataLength,
                        &newDataLength, &PyList_Type, &controlTuples,
                        &diffBlock, &diffBlockLength, &extraBlock,
                        &extraBlockLength))
    return NULL; /* allocate the memory for the new data */
  newData = PyMem_Malloc(newDataLength + 1);
  if (!newData)
    return PyErr_NoMemory();
  stats = 0;
  num = 0;
  diffPtr = diffBlock;
  extraPtr = extraBlock;
  numTuples = PyList_GET_SIZE(controlTuples);
  for (l = 0; numTuples > l; l++) {
    avctx = PyList_GET_ITEM(controlTuples, l);
    if (!PyTuple_Check(avctx)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple");
      return NULL;
    }
    if (3 != PyTuple_GET_SIZE(avctx)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple of size 3");
      return NULL;
    }
    stack = PyLong_AsLong(PyTuple_GET_ITEM(avctx, 0));
    sg = PyLong_AsLong(PyTuple_GET_ITEM(avctx, 1));
    mng_info = PyLong_AsLong(PyTuple_GET_ITEM(avctx, 2));
    if (newDataLength < num + stack ||
        diffBlock + diffBlockLength < diffPtr + stack ||
        extraBlock + extraBlockLength < extraPtr + sg) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + num, diffPtr, stack);
    diffPtr += stack;
    count = 0;
    while (stack > count) {
      if ((0 <= stats + count) && (origDataLength > stats + count))
        newData[num + count] += origData[stats + count];
      count++;
    }
    num += stack;
    stats += stack;
    memcpy(newData + num, extraPtr, sg);
    extraPtr += sg;
    num += sg;
    stats += mng_info;
  } /* confirm that a valid patch was applied */
  if (newDataLength != num || diffBlock + diffBlockLength != diffPtr ||
      extraBlock + extraBlockLength != extraPtr) {
    PyMem_Free(newData);
    PyErr_SetString(PyExc_ValueError, "corrupt patch (underflow)");
    return NULL;
  }
  flags = PyBytes_FromStringAndSize(newData, newDataLength);
  PyMem_Free(newData);
  return flags;
}