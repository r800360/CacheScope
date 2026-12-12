# Run CacheScope

Extract the entire archive to a folder you can write to. CacheScope runs locally and writes its results to disk.

## Desktop

Windows x64 comes with `bin/cachescope_gui.exe`. Open it, choose **Quick**, and select **Run benchmark**. Use **Open HTML report** to inspect the charts and **Open results folder** to find the CSV, JSON, and Markdown files.

The Linux x64 desktop archive includes `bin/cachescope_gui`. Launch it from a graphical session on Ubuntu 24.04 or a compatible system with OpenGL 3 support. The CLI in the same archive can also run from a terminal or over SSH.

## Terminal

Run these commands from the extracted CacheScope directory.

```powershell
.\bin\cachescope_cli.exe --preset quick --out results --open
.\bin\cachescope_compare.exe --out comparison.html results
```

```sh
./bin/cachescope_cli --preset quick --out results --open
./bin/cachescope_compare --out comparison.html results
```

Omit `--open` in a headless session. Run `cachescope_cli --info` for the CPU IDs available for pinning. For repeatability, use `--preset standard --repeat 3` and keep power, core placement, and background load comparable.

The downloaded archives include the two CLI programs. Check the platform list and execute instructions on the [download page](https://r800360.github.io/CacheScope/). The Windows and macOS downloads lack platform code signing. The release includes SHA-256 checksums for validating the files.

[Downloads and sample report](https://r800360.github.io/CacheScope/) · [Source and methodology](https://github.com/r800360/CacheScope)
