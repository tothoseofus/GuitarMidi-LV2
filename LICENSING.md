# Licensing and provenance

## Scope

This independently maintained piStomp/MODEP fork uses GPL-3.0-or-later for the project-authored plug-in code (core/, src/, ui/, MOD GUI code, plug-in build/test code and python/manifest-generator.py), following the LGPL-2.0-or-later conversion provision in section 3 of the original licence. Original copyright notices remain in place; Ken Spanks retains copyright in his original contributions. The historical licence notice and full LGPL v2 text are preserved in [python/LICENSE](python/LICENSE). This conversion does not purport to relicense third-party code, assets, data or models. File-specific licences take precedence for separately licensed material. The optional AnalysisApp and its vendored JUCE and SDK sources are outside this conversion; preserve their existing applicable terms and review before distribution. The separate testmidi.lv2 example retains its permissive notice; src/tflite_custom_op_example/minimal.cc retains Apache-2.0.

## Upstream record

| Event | Commit (geraldmwangi/GuitarMidi-LV2) | UTC |
|---|---|---|
| Last snapshot before custom model licence | [83c0b8546abd0d96fbdf235896512db995f6b872](https://github.com/geraldmwangi/GuitarMidi-LV2/commit/83c0b8546abd0d96fbdf235896512db995f6b872) | Before 25 Nov 2026 transition |
| Custom model licence added; root LGPL-2.0-or-later formalised | [81c606c92244fe06789fe264152dd9a758868737](https://github.com/geraldmwangi/GuitarMidi-LV2/commit/81c606c92244fe06789fe264152dd9a758868737) | 2026-11-25 12:00:33 |
| Performance/portability changes including XNNPACK cache guard | [3877f83db9a32c9f1d1bece0bef0cea18dcbee8e](https://github.com/geraldmwangi/GuitarMidi-LV2/commit/3877f83db9a32c9f1d1bece0bef0cea18dcbee8e) | 2026-11-25 12:11:24 |
| Plug-in GPL-3.0-or-later conversion | [a23ad96952dace3bb916ecb9c66b1912bccab696](https://github.com/geraldmwangi/GuitarMidi-LV2/commit/a23ad96952dace3bb916ecb9c66b1912bccab696) | 2026-11-25 12:42:47 |

In the [public upstream forum thread](https://www.lodi-audio.com/forum/thread/3), Gerald Mwangi confirmed on 17 November 2026 that the original root licence was intended to cover the entire repository, and on 27 November 2026 stated that the new licence applied to new clones and pulls. These statements support the historical licence provenance; they do not clear third-party rights. No private correspondence is reproduced here.

## Historical model and training files

The pre-conversion fork commit [154a8fe](https://github.com/tothoseofus/GuitarMidi-LV2/commit/154a8fe4cdaf7463338b39f6c789adb4ac55aa84) and the prior [v0.3.4](https://github.com/tothoseofus/GuitarMidi-LV2/tree/v0.3.4) release (15 November 2026) have identical Python trees (93 files). Compared with upstream 83c0b854, 92 of 93 files match; the sole difference is the LV2 manifest generator (fork URI change [ab99918](https://github.com/tothoseofus/GuitarMidi-LV2/commit/ab99918de6c28301a197763f6f449bc0123a8a76), 14 November 2026). All 21 model/weight blobs match. Upstream 81c606c9 added python/LICENSE without changing the other Python files. This fork does not adopt that custom licence or import newly restricted neural-network materials. The current conversion only adds a historical licence notice and updates the plug-in manifest generator in python/.

The production model is loaded separately at runtime, not embedded in the plug-in binary. It was last changed upstream in [0c47ffc5](https://github.com/geraldmwangi/GuitarMidi-LV2/commit/0c47ffc558153ab8aaa371958227727ca8cb8459) (6 September 2026 UTC, selected epoch 221). All hashes below are Git blob SHA-1 values, not raw file SHA-1 checksums.

| Path relative to python/ | Git blob SHA-1 |
|---|---|
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch111_valAcc0.9598_valPrec0.7875_valRecall0.5495.h5` | `2dfcf55081da735bdc20e2858fcf48ba2ead0ed3` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch113_valAcc0.9444_valPrec0.5756_valRecall0.6713.h5` | `f3845d36dbe35bb19506e83f3d49d7c75aa01b96` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch142_valAcc0.9514_valPrec0.6351_valRecall0.6325.h5` | `92301295658a81b54986e3821ed4ebb55e67357e` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch164_valAcc0.9594_valPrec0.7757_valRecall0.5531.h5` | `7eb9b4e45eff727fffb00e748bb6f6619d1ed63a` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch215_valAcc0.9528_valPrec0.6361_valRecall0.6571.h5` | `1f28303afdcaa7429e10b551f37967010ca96a7f` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch257_valAcc0.9549_valPrec0.6567_valRecall0.6881.h5` | `1e143b77f8752749c98722bffa96ed67288b8edd` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch304_valAcc0.9569_valPrec0.6700_valRecall0.7051.h5` | `8b35db4227e2ef1e007e9dfab1bdae80f5ca45e1` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch315_valAcc0.9571_valPrec0.6716_valRecall0.7050.h5` | `5b3dd5a0236ee235ec8ec35a6bfd543bc73ff5b7` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch340_valAcc0.9574_valPrec0.6748_valRecall0.7032.h5` | `aa7e1cf98eff426827bf47d92e3f4548ada148fa` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch60_valAcc0.9610_valPrec0.7751_valRecall0.6063.h5` | `c4d94306ba74ef09beb7aecd0e4af19a92a924a8` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_epoch97_valAcc0.9576_valPrec0.7683_valRecall0.5263.h5` | `ed4aa10a55a86ca50b953778e26974a012cb17de` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_staticmapping_epoch188_valAcc0.9729_valPrec0.8282_valRecall0.7175.keras` | `be64f96a57b460a35988bae098e4bffb8f5b3af2` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_staticmapping_epoch189_valAcc0.9761_valPrec0.8843_valRecall0.7125.keras` | `97d566a4fb22a95ab10964f38f4f1768a0a47fad` |
| `neuralnetmodelling/best-checkpoints/guitarmidi_staticmapping_epoch87_valAcc0.9747_valPrec0.8669_valRecall0.7097.keras` | `6560157a547e6bcb78bd6e1a1022df050f78e1d0` |
| `neuralnetmodelling/guitarmidi-2M.weights.h5` | `567a285b862fbb416a6755a5bbf0cfbe2088a18b` |
| `neuralnetmodelling/guitarmidi.keras` | `7512810df9fed368998b24f2d76ed502476b5bfa` |
| `neuralnetmodelling/guitarmidi.tflite` | `73faf5a9b76bad9c18d5b3fab283103ea526dbc4` |
| `neuralnetmodelling/guitarmidi.weights.h5` | `f36c0b7104b7a96bddf87cacd997f08cb24c3964` |
| `neuralnetmodelling/guitarmidi.weights.keras` | `2d7dfee7e5c90ecc933539fc925736cfd2e4c7dd` |
| `neuralnetmodelling/model_dir/guitarmidi-model-and-weights.keras` | `fedee837c2ebc595ea675a500080daaace48b3d9` |
| `neuralnetmodelling/model_dir/quantized_model.tflite` | `94749d10b047292fbb698f4adf2755dae239c2b3` |

Historical LGPL coverage is supported by the original grant and the author's confirmation, to the extent of the rights he controlled. SynthTab is identified by upstream as a training dataset; its non-commercial terms and any other dataset, recording, notebook or asset permissions require separate review. Whether such terms affect the trained weights is unresolved. This document is not legal clearance of third-party materials, nor a claim that a runtime-loaded model is necessarily an independent work for copyright purposes.

## Third-party notices

See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and the accompanying license texts in the installed bundle. Zita-resampler 1.11.2 is statically linked from the vendored upstream snapshot; its GPL-3.0-or-later terms are compatible with the plug-in licence. SpeexDSP is no longer part of the active plug-in build. Do not replace third-party licence notices with GPL headers. The transitive dependency and asset inventory must be reviewed against each actual release build.

## Corresponding source

The exact source revision for a release is the GitHub release tag/commit in this repository: https://github.com/tothoseofus/GuitarMidi-LV2/releases. Obtain it with `git clone --recurse-submodules https://github.com/tothoseofus/GuitarMidi-LV2.git`, `git checkout <release-tag>`, and `git submodule update --init --recursive`. GitHub's automatic source ZIP alone omits submodule contents. The TensorFlow submodule is pinned to a481b10260dfdf833a1b16007eead49c1d7febf3 in the audited build. CMake and the GitHub Actions workflows contain the build/installation scripts, dependency sources and pins (including vendored Zita-resampler 1.11.2 and TensorFlow Lite's CMake dependency modules). See THIRD_PARTY_NOTICES.md for source references. Preserve all applied build patches, including workflow patches.

Before publishing binaries, verify that recipients have equivalent access at no additional charge to complete corresponding source for the exact binaries, including required dependency source and build scripts, as required by GPLv3 section 6. Provide a complete source archive or clear, maintained directions to the exact source and dependencies alongside binary downloads; a tag link alone is not a guarantee of compliance. Verify availability and applicable dataset/asset permissions before wider distribution. This branch does not publish a release.

## References

- GNU LGPL v2, section 3: https://www.gnu.org/licenses/old-licenses/lgpl-2.0-standalone.html
- GNU GPL v3, especially sections 4–6: https://www.gnu.org/licenses/gpl-3.0.html
- Original upstream project: https://github.com/geraldmwangi/GuitarMidi-LV2
