# Peel r14

Start from the matching Peel-r14-source.tar.gz. It includes the r13 core source and the complete r13-to-r14 patch used by build-core.sh, the Zest Light frontend, the modified Mesa source, component licenses and cross-build settings. See BUILD.md at the top of the archive.

The runtime needs the bundled Mesa 26.3.1 Gallium library as well as the frontend and core. The A/B update installs all three with the new launcher defaults. SGSR and Zest remain optional.

For the release driver, use the existing 26.3.1 Panfrost changes plus mesa-bocache-glthread.patch. Build with the r13 cross configuration, strip libgallium using aarch64-linux-gnu-strip --strip-unneeded, then run pin-release-mesa.py on the stripped library. The script checks the entire input digest before replacing the GNU build ID and verifies the resulting digest. Keep the native build ID for other binaries.
