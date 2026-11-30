# Derby

[![pipeline](https://gitlab.com/lorax0/derby/badges/main/pipeline.svg)](https://gitlab.com/lorax0/derby/-/pipelines)
[![coverage](https://gitlab.com/lorax0/derby/badges/main/coverage.svg)](https://gitlab.com/lorax0/derby/-/pipelines)
[![license: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Derby is [Schelling's segregation model](https://en.wikipedia.org/wiki/Schelling%27s_model_of_segregation)
set in Warsaw, with Legia and Polonia fans in place of the two groups. Each fan only wants some of
the people nearby to support the same club, but over a few dozen years the city still splits into
separate Legia and Polonia areas. The simulation is written in C++23. It runs from the command line
and in the browser, where the same code is compiled to WebAssembly.

**[Try it in the browser](https://lorax0.gitlab.io/derby/)**

![2500 fans with 60% tolerance, from a random city to separate areas in 33 years](docs/derby.gif)

## The model

- Each fan looks at everyone within the **radius**, using either a circle or a square neighbourhood.
- If fewer than the **tolerance** of those neighbours support the same club, the fan is unhappy.
  A fan with nobody nearby is happy.
- Each year every unhappy fan moves the length of one **step** in a random direction. All fans
  decide based on the city as it was at the start of the year.
- The run ends when everybody is happy.

**Segregation** is the average share of a fan's neighbours who support the same club. A random
city with as many Legia fans as Polonia fans starts near 50%.

There are three versions of the city:

| Open torus | Warsaw | Lattice |
|:---:|:---:|:---:|
| ![](docs/derby.gif) | ![](docs/warsaw.png) | ![](docs/lattice.png) |
| A square map that wraps around at the edges, so it has no border districts | The Vistula splits the city, and moving fans head for their club's stadium | Schelling's original grid, where unhappy fans move to an empty cell they like |

### Warsaw

`--map warsaw` gives a map with edges and a rough sketch of the city, with north at the top:

- **The Vistula:** nobody lives in the river, and fans on the other bank do not count as
  neighbours.
- **The stadiums:** Polonia's on Konwiktorska Street near the Old Town and Legia's on Łazienkowska
  Street, both on the west bank.
- **Pull** (`--pull`, 0 to 1): how much an unhappy fan heads for their own club's stadium
  instead of a random direction. With some pull, the areas around the stadiums fill with that
  club's fans.

### Lattice

`--model lattice` is the setup from Schelling's 1971 paper: a grid of cells (wrapping around at the
edges), some of them empty. Every year the unhappy fans, in random order, move to a random empty
cell where they would be happy. Fans who cannot find one stay where they are.

## What it shows

Schelling's point was that mild preferences add up to strong segregation. This table comes from
`derby-sweep`: for each tolerance it averages 5 runs with 2000 fans, half of them Legia.

| Tolerance | Segregation at the start | Segregation at the end | Still unhappy | Settled in |
|---:|---:|---:|---:|---:|
| 10% | 50.1% | 50.2% | 0.0% | 1 year |
| 20% | 50.1% | 50.9% | 0.0% | 4 years |
| 30% | 50.1% | 54.5% | 0.0% | 8 years |
| 40% | 50.1% | 69.3% | 0.0% | 26 years |
| 50% | 50.1% | 82.6% | 0.0% | 31 years |
| 60% | 50.1% | 93.0% | 0.0% | 37 years |
| 70% | 50.1% | 97.9% | 0.0% | 70 years |
| 80% | 50.1% | 54.8% | 88.3% | 0 of 5 runs |
| 90% | 50.1% | 49.9% | 99.9% | 0 of 5 runs |

- **40% to 50% tolerance:** fans who would be fine as a minority still end up with about 70–80%
  of their neighbours supporting their own club.
- **80% and above:** almost no place in the city satisfies anyone, so fans keep moving and the
  city stays mixed.

## The browser version

![The browser version on the Warsaw map](docs/web.png)

The page has sliders for every setting, a chart of segregation over the years, and a mark on every
fan who wants to move. The settings are kept in the address, so a link opens the same city with
the same seed, for example
[60% tolerance in Warsaw](https://lorax0.gitlab.io/derby/?model=continuous&tolerance=60&map=warsaw&pull=40&seed=3).

## Performance

Neighbours are found with a uniform grid of cells at least one radius wide, so a fan only checks
the 3 × 3 cells around it. The fans are stored in cell order, so those cells are next to each other
in memory. Results from `derby_bench` (Google Benchmark) on an AMD Ryzen 7 5700U, with the map
growing so that every fan has about 16 neighbours:

| Fans | Grid | Every pair | Speed-up |
|---:|---:|---:|---:|
| 1,000 | 0.94 ms | 17.9 ms | 19× |
| 10,000 | 10.0 ms | 1,770 ms | 177× |
| 100,000 | 97.6 ms | about 170 s | about 1,700× |
| 1,000,000 | 1.04 s | | |

The grid handles about a million fans per second at every size. A whole year of 100,000 fans
(finding the neighbours once, then moving) takes 96 ms.

## Building

Requires CMake 3.25+, Ninja and GCC 14+ or Clang 19+. GoogleTest and Google Benchmark are
downloaded during the build.

```bash
cmake --preset release
cmake --build --preset release
ctest --preset release
```

The other presets:

| Preset | What it builds |
|---|---|
| `debug` | AddressSanitizer + UBSan, warnings as errors |
| `bench` | the benchmarks: `build/bench/bench/derby_bench` |
| `coverage` | coverage instrumentation for gcovr |
| `fuzz` | a libFuzzer target for the population file parser (needs Clang) |
| `web` | the browser version (run with `emcmake`) |

To build and serve the browser version locally:

```bash
emcmake cmake --preset web
cmake --build --preset web
python3 -m http.server -d build/web/site 8000
```

## Usage

```bash
derby                                          # 2000 fans, tolerance 50%, prints a table per year
derby --tolerance 0.6 --gif city.gif           # also saves an animated GIF
derby --map warsaw --pull 0.4 --gif warsaw.gif # the Vistula and the stadiums
derby --model lattice --width 80 --vacancy 0.2 # Schelling's original grid
derby --fans 5000 --legia 0.3 --seed 42        # a Polonia-majority city
derby --metric square --radius 8 --frames out/ # one PPM image per year
derby --load examples/two-streets.txt --size 40 --radius 4
derby --save final.txt                         # write the final city as a population file
```

```
Derby: 2000 fans (994 Legia, 1006 Polonia) on a 100 x 100 map, seed 1
radius 5, step 5, tolerance 50.0%, circle neighbourhood

 year   unhappy   moved  segregation   alone
    0     43.3%       -        50.7%       0
    1     31.1%     866        55.7%       0
    2     23.9%     623        60.5%       0
  ...
```

`derby --help` lists all the options. Runs are reproducible: the seed is printed at the start, and
`--seed` repeats a run exactly.

### Population files

Each line has one fan: `x y club`, where the club is `Legia` or `Polonia` (case does not matter).
Blank lines are skipped and `#` starts a comment:

```
# x  y  club
12.5 80 Legia
3    4  Polonia
```

Errors give the line number, for example `city.txt:3: unknown club "Wisla" (expected Legia or Polonia)`.

## How it is built

- **`src/core`**: the simulation, with no input or output. It contains the continuous model with
  its neighbour grid, the terrain (river and stadiums), the lattice model, population files, and
  PPM and GIF output.
- **Same result everywhere:** the model uses its own random generator (xoshiro256\*\*) instead of
  `<random>`, whose distributions differ between standard libraries. Random directions are drawn
  without `sin`/`cos`, and the core is built with `-ffp-contract=off`. Unit tests pin the numbers
  of a few runs, and end-to-end tests check that the browser version shows the same ones.
- **`src/cli`**: the command line program. It writes PPM frames and animated GIFs with its own
  LZW encoder, so no image libraries are needed.
- **`src/web`** and **`web/`**: Embind bindings and a plain JavaScript page that draws the city on
  a canvas.
- **Tests:** GoogleTest unit tests (among them a check of the grid against brute-force neighbour
  counting, and a GIF round trip through an independent decoder), command line tests in CTest,
  Playwright tests in Chromium and Firefox, and a libFuzzer target for the population parser.
- **CI:** clang-format, clang-tidy, GCC and Clang builds, sanitizers, coverage, fuzzing, Linux and
  Windows binaries, and deployment to GitLab Pages.

## History

Derby started in 2023 as *Kibic*, a university semester project. That version asked for the
parameters interactively and wrote PPM files.

## License

[MIT](LICENSE)
