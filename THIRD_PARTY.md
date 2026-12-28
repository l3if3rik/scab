# Third-party software

Scab uses Blood 0.0.25 and the following tools or libraries, depending on the variant:

- **Blood, standard library, and Blood-UI:** [anomalyco/blood](https://github.com/anomalyco/blood/tree/v0.0.25), MIT license. The included Blood notices provide additional information, including Unicode data licenses.
- **FLTK 1.4.5:** [FLTK](https://www.fltk.org/), GNU Library General Public License v2 with the FLTK exception for static linking. The original license, including the exception, is included. Setup verifies the unchanged source archive against a pinned SHA-256 checksum.
- **LLVM/Clang 21.1.8:** Build tools, licensed under Apache-2.0 with LLVM exceptions; not included in the distributed editor executables. Setup uses the official Windows archive if no suitable compiler is installed.
- **UPX 5.3.1:** [Official release](https://github.com/upx/upx/releases/tag/v5.3.1), used to compress Windows executables. The original `UPX-LICENSE.txt` (including the UPX exception) and `UPX-COPYING.txt` are included in `docs/licenses/` and distributed with the programs.

Original license texts are stored in `docs/licenses/` and copied into `dist/<platform>/<backend>/licenses/` during the build. Distributing both GUI libraries' notices does not create a runtime dependency between the backends.
