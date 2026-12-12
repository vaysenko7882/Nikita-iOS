# Unsigned iPhone build

This branch contains Kromka from the supplied Kromka-iPhone(1).zip archive.
The original 51 files are verified against SOURCE-SHA256.txt before compilation.
Media/matter.bin is stored as matter.bin.gz to reduce transfer size; decompression
restores the original bytes. Before opening the Xcode project locally, run:

```sh
cd Kromka
gzip -d Media/matter.bin.gz
```

Build an unsigned Release package on a Mac with an iPhoneOS SDK:

```sh
bash Build-IPA.sh
```

The script runs the existing game logic suite, builds arm64 for physical iPhones,
verifies the iOS platform and absence of a code signature, and produces
build/ipa/Kromka-unsigned.ipa, its SHA-256 checksum, and Build.json.
Sign the IPA with your own Apple certificate and provisioning profile before
installation. The minimum system version is iOS 16. Device runtime testing is
separate from compilation.

GitHub Actions runs automatically on pushes to build/kromka-iphone-20261212.
The compiled IPA is retained as a workflow artifact for 14 days.
