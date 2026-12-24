# Teal

A guitar amp and cab simulator that goes from clean to death metal: six amp voices and two blended speaker cabs with an impulse response loader. VST3 plugin and standalone app.

![Teal](docs/img/main.jpg)

## Download

Get the latest build from **[Releases](https://github.com/LexLongcoding/TealAmp/releases/latest)**: Windows, macOS and Linux, each with the VST3 and a standalone app for playing without a DAW.
The **[User Manual (PDF)](docs/Teal-User-Manual.pdf)** covers installation, every control, tips, and the full preset and cab lists.

## Features

- **Six voices:** Clean, Chime, Crunch, Lead, Doom and Death, with gain, a passive tone stack, presence, depth, master and a noise gate
- **139 cabs** (69 guitar, 70 bass) by Darwin's Cat. Blend two, align them in time, and set cuts, distance and pan for each while the response curve follows
- **Load your own WAV** impulse responses into either cab
- **Just the amp and cabs:** made to sit between your own pedal and effect plugins, such as [Big Puff](https://github.com/LexLongcoding/BigPuff)
- **77 presets**, from jazz, country and surf to doom, djent and black metal, plus three for bass. Your own presets are shared between plugin and standalone
- Resizable panel, zero reported latency, 4x oversampling

## How it works

Each preamp stage is a tube model with grid conduction and bias shift, the tone stacks are the passive networks solved as third-order filters, and the push-pull power amp sags (`dsp/Amp.h`). Both cabs are baked into one stereo response and convolved directly, which is why there is no added latency (`dsp/Cab.h`). `test/stack_check.py` compares the tone stack with a nodal solution, `test/t.cpp` stress-tests the engine and `test/wav.cpp` checks the WAV loader.

## Building

| System | Command |
|---|---|
| Linux | `make` (needs OpenGL, X11, Xext, Xrandr and Xcursor headers) |
| macOS | `make MACOS_UNIVERSAL=true` |
| Windows, cross-compiled from Linux | `make WINDOWS=true CC=x86_64-w64-mingw32-gcc-posix CXX=x86_64-w64-mingw32-g++-posix AR=x86_64-w64-mingw32-ar` |

Results go to `bin/`. The panel artwork comes from `ui/gen_ui.py` and `ui/embed.py`, and the manual from `docs/build_manual.py`.

Builds and releases are made by GitHub Actions, which also runs [pluginval](https://github.com/Tracktion/pluginval) on all three systems. To publish a new release, bump the number in `VERSION`, update `docs/RELEASE_NOTES.md` and push to `main`.

## License

The Teal source code is under the [MIT license](LICENSE). These parts keep their own terms: the cab impulse responses (CC BY 4.0, credit Darwin's Cat), the fonts (SIL Open Font License) and the libraries in `dpf/` and `third_party/`.

## Credits

- Impulse responses: IR: Darwin's Cat, [darwinscat.com](https://darwinscat.com), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Shortened to 43 ms and leveled for Teal.
- Fonts: Shrikhand and Fira Sans, SIL Open Font License.
- Software: [DPF](https://github.com/DISTRHO/DPF) and pugl (ISC), NanoVG (zlib), [miniaudio](https://miniaud.io) (public domain or MIT-0).

Teal is an independent project, not affiliated with or endorsed by any amplifier, pedal or speaker maker.
