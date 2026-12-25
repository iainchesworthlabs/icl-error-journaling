# Field Test

[![CI](https://github.com/iainchesworthlabs/icl-error-journaling/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/iainchesworthlabs/icl-error-journaling/actions/workflows/ci.yml)

An iPhone and iPad app for logging errors during software and hardware testing sessions through the day and sharing the
log. The app has no account. Its only network use is the Tracy profiler, which the App Store version starts only from
a hidden page ([Profiling](docs/profiling.md)). Android and desktop builds (Mac, Windows and Linux) are made and
tested in CI, and are not released.

"ICL Error Journaling" was the first name of the app. The repository, the executable (`error-journaling`) and the code
(`error_journaling`, `ej_*`) keep it; everything a user sees says Field Test.

## Build and test

The app is C++23 and Qt Quick. It builds with CMake presets and vcpkg, tests with Catch2 and CTest, and uses the shared CI,
release and repository settings in [icl-common-infra](https://github.com/iainchesworthlabs/icl-common-infra).
[Building](docs/building.md) lists the prerequisites.

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

## Documentation

- [For developers](docs/developers.md): design, building, architecture, testing, CI and releasing.
- [User guide](https://iainchesworthlabs.com/field-test/guide/): the published guide. Its source is `docs/guide/`.
- [Changelog](CHANGELOG.md).
- [Instructions for coding agents](AGENTS.md), which also hold the working rules of the repository.

## Licence

GPL-3.0-or-later. Contributions need a DCO sign-off (`git commit -s`).
