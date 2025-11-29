#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include "speechfeat/speechfeat.h"

/* 轉成 float* 的小工具 */
static int pyseq_to_float_buffer(PyObject* seq, float** out_buf, Py_ssize_t* out_len)
{
    PyObject* fast = PySequence_Fast(seq, "argument must be a sequence");
    if (!fast) return 0;

    Py_ssize_t n = PySequence_Fast_GET_SIZE(fast);
    float* buf = (float*)PyMem_Malloc(sizeof(float) * (size_t)n);
    if (!buf) {
        Py_DECREF(fast);
        PyErr_NoMemory();
        return 0;
    }

    for (Py_ssize_t i = 0; i < n; ++i) {
        PyObject* item = PySequence_Fast_GET_ITEM(fast, i);
        double v = PyFloat_AsDouble(item);
        if (PyErr_Occurred()) {
            PyMem_Free(buf);
            Py_DECREF(fast);
            return 0;
        }
        buf[i] = (float)v;
    }

    Py_DECREF(fast);
    *out_buf = buf;
    *out_len = n;
    return 1;
}

/* ===== rms(seq) ===== */
static PyObject* py_rms(PyObject* self, PyObject* args)
{
    PyObject* seq;
    if (!PyArg_ParseTuple(args, "O", &seq)) {
        return NULL;
    }

    float* buf = NULL;
    Py_ssize_t n = 0;
    if (!pyseq_to_float_buffer(seq, &buf, &n)) {
        return NULL;
    }

    float energy = sf_rms_energy(buf, (size_t)n);

    PyMem_Free(buf);
    return PyFloat_FromDouble((double)energy);
}

/* ===== pitch(frame, sample_rate, fmin, fmax) ===== */
static PyObject* py_pitch(PyObject* self, PyObject* args)
{
    PyObject* seq;
    int sample_rate;
    double fmin, fmax;

    if (!PyArg_ParseTuple(args, "Oidd", &seq, &sample_rate, &fmin, &fmax)) {
        return NULL;
    }

    float* buf = NULL;
    Py_ssize_t n = 0;
    if (!pyseq_to_float_buffer(seq, &buf, &n)) {
        return NULL;
    }

    float f0 = sf_pitch_estimate_frame(buf, (size_t)n, sample_rate, (float)fmin, (float)fmax);

    PyMem_Free(buf);
    return PyFloat_FromDouble((double)f0);
}

/* ===== fbank(frame, sr, fft_size, num_mel, fmin, fmax) -> list ===== */
static PyObject* py_fbank(PyObject* self, PyObject* args)
{
    PyObject* seq;
    int sample_rate, fft_size, num_mel;
    double fmin, fmax;

    if (!PyArg_ParseTuple(args, "Oiii dd", &seq, &sample_rate, &fft_size, &num_mel, &fmin, &fmax)) {
        /* PyArg_ParseTuple 的格式字串中不能有空白，重試不含空白 */
    }

    /* 正確格式（無空白）：Oiiidd */
    if (!PyArg_ParseTuple(args, "Oiiidd", &seq, &sample_rate, &fft_size, &num_mel, &fmin, &fmax)) {
        return NULL;
    }

    float* buf = NULL;
    Py_ssize_t n = 0;
    if (!pyseq_to_float_buffer(seq, &buf, &n)) {
        return NULL;
    }

    sf_fbank_t* h = sf_fbank_create(sample_rate, fft_size, num_mel, (float)fmin, (float)fmax);
    if (!h) {
        PyMem_Free(buf);
        PyErr_SetString(PyExc_RuntimeError, "sf_fbank_create failed");
        return NULL;
    }

    float* out = (float*)PyMem_Malloc(sizeof(float) * (size_t)num_mel);
    if (!out) {
        sf_fbank_destroy(h);
        PyMem_Free(buf);
        PyErr_NoMemory();
        return NULL;
    }

    sf_fbank_compute(h, buf, (size_t)n, out);

    PyObject* list = PyList_New(num_mel);
    if (!list) {
        PyMem_Free(out);
        sf_fbank_destroy(h);
        PyMem_Free(buf);
        return NULL;
    }

    for (int i = 0; i < num_mel; ++i) {
        PyObject* v = PyFloat_FromDouble((double)out[i]);
        PyList_SET_ITEM(list, i, v);
    }

    PyMem_Free(out);
    sf_fbank_destroy(h);
    PyMem_Free(buf);

    return list;
}

/* ===== mfcc(frame, sr, fft_size, num_mel, num_mfcc, fmin, fmax) -> list ===== */
static PyObject* py_mfcc(PyObject* self, PyObject* args)
{
    PyObject* seq;
    int sample_rate, fft_size, num_mel, num_mfcc;
    double fmin, fmax;

    if (!PyArg_ParseTuple(args, "Oiiiidd", &seq, &sample_rate, &fft_size, &num_mel, &num_mfcc, &fmin, &fmax)) {
        return NULL;
    }

    float* buf = NULL;
    Py_ssize_t n = 0;
    if (!pyseq_to_float_buffer(seq, &buf, &n)) {
        return NULL;
    }

    sf_mfcc_t* h = sf_mfcc_create(sample_rate, fft_size, num_mel, num_mfcc, (float)fmin, (float)fmax);
    if (!h) {
        PyMem_Free(buf);
        PyErr_SetString(PyExc_RuntimeError, "sf_mfcc_create failed");
        return NULL;
    }

    float* out = (float*)PyMem_Malloc(sizeof(float) * (size_t)num_mfcc);
    if (!out) {
        sf_mfcc_destroy(h);
        PyMem_Free(buf);
        PyErr_NoMemory();
        return NULL;
    }

    sf_mfcc_compute(h, buf, (size_t)n, out);

    PyObject* list = PyList_New(num_mfcc);
    if (!list) {
        PyMem_Free(out);
        sf_mfcc_destroy(h);
        PyMem_Free(buf);
        return NULL;
    }

    for (int i = 0; i < num_mfcc; ++i) {
        PyObject* v = PyFloat_FromDouble((double)out[i]);
        PyList_SET_ITEM(list, i, v);
    }

    PyMem_Free(out);
    sf_mfcc_destroy(h);
    PyMem_Free(buf);

    return list;
}

static PyMethodDef SpeechFeatMethods[] = {
    {"rms",   py_rms,   METH_VARARGS, "Compute RMS energy of a sequence of floats."},
    {"pitch", py_pitch, METH_VARARGS, "Estimate F0 (Hz) from a frame."},
    {"fbank", py_fbank, METH_VARARGS, "Compute FBANK log energies for one frame."},
    {"mfcc",  py_mfcc,  METH_VARARGS, "Compute MFCC for one frame."},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef speechfeatmodule = {
    PyModuleDef_HEAD_INIT,
    "_speechfeat",
    "C backend for speechfeat.",
    -1,
    SpeechFeatMethods
};

PyMODINIT_FUNC PyInit__speechfeat(void)
{
    return PyModule_Create(&speechfeatmodule);
}
