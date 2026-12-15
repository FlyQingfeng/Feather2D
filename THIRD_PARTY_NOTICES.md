# Third-Party Notices

This repository bundles the following third-party libraries under `libs/`:

## raylib

- Files: `libs/raylib/`
- Project: https://www.raylib.com
- License: zlib (see the license header in `libs/raylib/include/raylib.h`)
- Local modification to the 4.2 header only: a separate include guard permits `FeatherTypes.h` to import types and constants without the function declarations. The prebuilt binaries are unchanged.

## cJSON

- Files: `libs/cjson/`
- Project: https://github.com/DaveGamble/cJSON
- License: MIT (see the license header in `libs/cjson/include/cJSON.h`)

## Standalone Asio 1.34.2

- Archive: `libs/asio/asio-1.34.2.tar.gz` (unmodified upstream source, only headers are extracted)
- Source: https://codeload.github.com/chriskohlhoff/asio/tar.gz/refs/tags/asio-1-34-2
- SHA-256: `f3bac015305fbb700545bd2959fbc52d75a1ec2e05f9c7f695801273ceb78cf5`
- License: Boost Software License 1.0 (see `libs/asio/LICENSE_1_0.txt`)
