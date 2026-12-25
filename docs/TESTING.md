# Testing evidence

## Automated CI

GitHub Actions run [Native build #14](https://github.com/abhinavgiri45/giri-browser/actions/runs/51753772110) passed in a Debian 12 container. It used GCC 12.2.0 and Debian Qt/Qt WebEngine 6.4.2 packages. The run configured CMake, built the executable, created `giri-browser_0.1.0_amd64.deb`, installed it with apt, and verified the executable, desktop entry, and 48/64/128/256/512 pixel icon paths. The package SHA-256 is `80aa9eac05034faecfac77490e79b6ae778642bf124f016b9726a208e83a07bf`.

The exact CI commands are recorded in `.github/workflows/build.yml`. The repository has no CTest targets yet. The run did not start a graphical browser or navigate to websites.

## Not tested

- Automated unit, integration, or security test suites.
- TLS errors, renderer crash recovery, permissions, private mode, or profile separation.
- Chromium sandbox status or software-rendering behavior.
- Installation in a clean runtime-only Debian 12 VM.
- Genuine X11 session, desktop menu/taskbar rendering, or Intel HD 2000 hardware.
- Startup, memory, multi-tab, and navigation benchmarks.
