# Testing evidence

## Automated CI

GitHub Actions run [Native build #20](https://github.com/abhinavgiri45/giri-browser/actions/runs/51756511152) passed in a Debian 12 container. It used GCC 12.2.0 and Debian Qt/Qt WebEngine 6.4.2 packages. The run configured CMake, built the application and test executable, passed CTest, created `giri-browser_0.1.0_amd64.deb`, installed it with apt, and verified the executable, desktop entry, and 48/64/128/256/512 pixel icon paths. The CTest executable contains seven test slots. Package SHA-256: `2dfd203f5f58b6401f68c9bae646d2584c982279a042995bb4cd11c86b482cd2`.

The exact CI commands are recorded in `.github/workflows/build.yml`. The run did not start a graphical browser or navigate to websites. The tests do not cover WebEngine integration, interactive permission prompts, certificate errors, or profile isolation.

## Not tested

- WebEngine integration and security suites.
- TLS errors, renderer crash recovery, interactive permission behavior, private mode, or profile separation.
- Chromium sandbox status or software-rendering behavior.
- Installation in a clean runtime-only Debian 12 VM.
- Genuine X11 session, desktop menu/taskbar rendering, or Intel HD 2000 hardware.
- Startup, memory, multi-tab, and navigation benchmarks.
