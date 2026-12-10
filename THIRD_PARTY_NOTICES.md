# Third-party notices

GuitarMidi-LV2 includes or links third-party components. They retain their original licences and copyright notices. This inventory is scoped to the audited normal LV2 build; optional AnalysisApp/JUCE and development examples have their own terms and are not part of the normal release binaries.

| Component | Source / licence information |
|---|---|
| TensorFlow Lite | https://github.com/tensorflow/tensorflow/tree/a481b10260dfdf833a1b16007eead49c1d7febf3 — Apache-2.0; retain upstream notices |
| XNNPACK | https://github.com/google/XNNPACK/tree/25b42dfddb0ee22170d73ff0d4b333ea1e6edfeb — BSD-3-Clause |
| Zita-resampler 1.11.2 | [Vendored upstream snapshot](https://github.com/geraldmwangi/GuitarMidi-LV2/tree/3f498a5b98845d62767acf86d0d6a32a655ed0d0/ext/zita-resampler-1.11.2) — GPL-3.0-or-later; original COPYING and AUTHORS installed; MSVC-only mutex compatibility patch in this fork |
| Abseil | https://github.com/abseil/abseil-cpp/tree/d38452e1ee03523a208362186fd42248ff2609f6 — Apache-2.0 |
| Eigen | https://gitlab.com/libeigen/eigen/-/tree/dcbaf2d608f306450f1e74949eb87e9a22a7ef4b — primarily MPL-2.0; retain component notices |
| Ruy | https://github.com/google/ruy/tree/3286a34cc8de6149ac6844107dfdffac91531e72 — Apache-2.0 |
| Gemmlowp | https://github.com/google/gemmlowp/tree/16e8662c34917be0065110bfcd9cc27d30f52fdf — Apache-2.0 |
| cpuinfo | https://github.com/pytorch/cpuinfo/tree/8a9210069b5a37dd89ed118a783945502a30a4ae — see original licence |
| FlatBuffers, FarmHash, FFT2D, ML dtypes, FP16, FXdiv, pthreadpool, NEON_2_SSE, KleidiAI | See pinned TensorFlow CMake modules and the respective upstream/vendored notices; preserve original terms |
| LV2 headers, X11 and Cairo (native UI on Linux) | Original system dependency licences apply; see upstream and distribution copyright notices |

The exact fetched dependency versions and licence texts are controlled by the TensorFlow submodule's tensorflow/lite/tools/cmake/modules and the build workflows. The bundle installs licence files from the actual build source trees where available, and the vendored dependency licence files with their paths preserved. This is not yet an exhaustive transitive dependency, generated code, artwork or dataset rights audit. Verify the contents and corresponding source for each distributed binary; retain all required licence and NOTICE files.

The historical model licence and provenance are documented in MODEL-LICENSE.txt and LICENSING.md. No new non-commercial licence has been applied to the historic materials.
