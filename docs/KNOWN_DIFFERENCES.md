# Known differences and original hashes

Measured by compiling and linking all eleven DLLs from this source tree with `build/build.py --module all --identical`.
No converter DLL was executed or loaded. `BUILD_RESULTS.json` is the machine-readable receipt.

| DLL | Bytes | Original SHA-256 | Result |
|---|---:|---|---|
| defaultconvert.dll | 57,344 | `03363ea62b47016c05a669e3223734d8f20380f114edffa61a1bf134d925149b` | IDENTICAL |
| configstringconvert.dll | 53,248 | `1d8ffd220d364c7859b54e3b7cd553f6c892e906aaa3c85c814100df35768b96` | IDENTICAL |
| xmodelalias.dll | 77,824 | `39a3577fb3b9ea8284fce2be08359cb716c41479259364579be404ac75ace1e3` | IDENTICAL |
| mptype.dll | 86,016 | `12287a8e5cb3e6db60ee6d2c0885a4dfbe1fcbd9fced686c777e6492dfcf7b74` | IDENTICAL |
| aitype.dll | 86,016 | `70d447f2e1e69c9650ee81da58cb8241fdfbfde7cc5f08ea947b49233428adf0` | IDENTICAL |
| character.dll | 81,920 | `f68f59dd9a8317f305390ee4775999ca4db7eb7d186f2735f9bbf72e1e405a2b` | IDENTICAL |
| shader.dll | 638,976 | `5b30b59abd503e172c5567cbd7311a3cf27a1b791b93f7ebc8036b5f8dc19a02` | IDENTICAL |
| xanim.dll | 163,840 | `4f22c1c306b7842db8144083ccf73d3b50d28fd786313ca2786edfa028ff2c0a` | IDENTICAL |
| xmodel.dll | 446,464 | `457370c2a4845a2b805e340df87e939e319c07c0adbc34d6498cca06b8c2ed56` | IDENTICAL |
| light.dll | 446,464 | `f134050af032b986474924756134c22075f0b0c2fc7cb98973dff7d1ec70a97e` | IDENTICAL |
| material.dll | 528,384 | `7dad6e584f8da3d1c44ec2975f526e7b3f4a664d1df1ca9084348b9156a34782` | IDENTICAL |

There are no known differences. Identity covers the entire image after the recorded link timestamp (and, for light.dll and
shader.dll, the debug GUID and age) is restored. Code, data, sections, imports, relocations and Rich entries come from the
compiler and linker; the ordinary link output is kept separately and no bytes are patched.

What byte identity does and does not prove is described in [RECONSTRUCTION_NOTES.md](RECONSTRUCTION_NOTES.md).
