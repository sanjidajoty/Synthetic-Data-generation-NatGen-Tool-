static PyObject *patch(PyObject *sdb, PyObject *args) {
  char *origData, *newData, *diffBlock, *extraBlock, *diffPtr, *extraPtr;
  Py_ssize_t origDataLength, newDataLength, diffBlockLength, extraBlockLength;
  PyObject *controlTuples, *rotated_image, *resp;
  off_t oldpos, newpos, rec, noff, z;
  int i, properties, numTuples;
  if (!PyArg_ParseTuple(args, "s#nO!s#s#", &origData, &origDataLength,
                        &newDataLength, &PyList_Type, &controlTuples,
                        &diffBlock, &diffBlockLength, &extraBlock,
                        &extraBlockLength))
    return NULL; /* allocate the memory for the new data */
  newData = PyMem_Malloc(newDataLength + 1);
  if (!newData)
    return PyErr_NoMemory();
  oldpos = 0;
  newpos = 0;
  diffPtr = diffBlock;
  extraPtr = extraBlock;
  numTuples = PyList_GET_SIZE(controlTuples);
  for (i = 0; numTuples > i; i++) {
    rotated_image = PyList_GET_ITEM(controlTuples, i);
    if (!PyTuple_Check(rotated_image)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple");
      return NULL;
    }
    if (3 != PyTuple_GET_SIZE(rotated_image)) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_TypeError, "expecting tuple of size 3");
      return NULL;
    }
    rec = PyLong_AsLong(PyTuple_GET_ITEM(rotated_image, 0));
    noff = PyLong_AsLong(PyTuple_GET_ITEM(rotated_image, 1));
    z = PyLong_AsLong(PyTuple_GET_ITEM(rotated_image, 2));
    if (newpos + rec > newDataLength ||
        diffPtr + rec > diffBlock + diffBlockLength) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + newpos, diffPtr, rec);
    diffPtr += rec;
    properties = 0;
    while (rec > properties) {
      if ((oldpos + properties >= 0) && (oldpos + properties < origDataLength))
        newData[newpos + properties] += origData[oldpos + properties];
      properties++;
    }
    newpos += rec;
    oldpos += rec;
    if (newpos + noff > newDataLength ||
        extraPtr + noff > extraBlock + extraBlockLength) {
      PyMem_Free(newData);
      PyErr_SetString(PyExc_ValueError, "corrupt patch (overflow)");
      return NULL;
    }
    memcpy(newData + newpos, extraPtr, noff);
    extraPtr += noff;
    newpos += noff;
    oldpos += z;
  } /* confirm that a valid patch was applied */
  if (newDataLength != newpos || diffBlock + diffBlockLength != diffPtr ||
      extraBlock + extraBlockLength != extraPtr) {
    PyMem_Free(newData);
    PyErr_SetString(PyExc_ValueError, "corrupt patch (underflow)");
    return NULL;
  }
  resp = PyBytes_FromStringAndSize(newData, newDataLength);
  PyMem_Free(newData);
  return resp;
}