# Slideshow Optimizer in C

C implementation of a slideshow optimization pipeline: dataset parsing, statistical analysis, slide generation, greedy sequencing, and cycle-cut refinement.

## Project Overview

Given a set of photos, each with orientation (`O` horizontal, `V` vertical) and associated tags, the program:

1. prints requested dataset statistics,
2. builds slideshow slides from photos,
3. orders slides to maximize transition interest,
4. applies a cycle-cut optimization step,
5. prints score and final slideshow.

Transition interest between slides `A` and `B` is:

`min(common_tags(A,B), only_A_tags, only_B_tags)`

## Input Format

The program reads from a file passed via command line:

```text
N
orient_i n_tags_i tag_1 tag_2 ... tag_k
...
```

Where:
- `N` = number of photos
- `orient_i` is `O` or `V`
- each tag is a string (max 50 chars in this implementation)

Run:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 main.c foto.c slide.c interesse.c -o slideshow
./slideshow dataset.txt
```

## Architecture

- `main.c`
  - input loading,
  - statistical analysis,
  - slide construction,
  - greedy ordering,
  - cycle optimization,
  - output and cleanup.
- `foto.c/.h`
  - photo tag loading,
  - per-photo tag sort + deduplication,
  - photo memory deallocation.
- `slide.c/.h`
  - slide constructors (single and vertical-pair),
  - linear-time union of sorted tag lists,
  - slide memory deallocation.
- `interesse.c/.h`
  - linear-time interest computation using two-pointer scan on sorted tags.

## Pipeline

### 1. Data Loading

- reads `N` photos,
- dynamically allocates tag arrays,
- sorts tags per photo and removes duplicates.

This guarantees ordered tag lists, enabling linear set operations later.

### 2. Preliminary Analysis

- counts horizontal/vertical photos,
- computes histogram of photos by number of tags,
- computes distinct tag frequencies by:
  - collecting all tags,
  - sorting once,
  - linear compression into `(tag, frequency)`.

### 3. Slide Construction

- horizontal photos become single slides,
- vertical photos are paired greedily,
- pair quality uses `union_size` (maximize) and `common_size` (minimize on tie),
- common tags are computed in linear time on sorted arrays.

### 4. Greedy Slide Sequencing

Builds slideshow order incrementally by choosing, at each step, the unused slide with maximum transition interest from the current last slide.

Tie-breakers are deterministic on `(common, only_left, only_right)`.

### 5. Cycle-Cut Refinement

- interprets sequence as a cycle by adding closing edge (last -> first),
- removes the worst cycle edge,
- rotates order accordingly.

Edge metrics are cached during sequencing to support fast cycle refinement.

## Complexity Analysis

Let:
- `nf` = number of photos,
- `nv` = number of vertical photos,
- `ns` = number of slides,
- `T` = total number of tags in input,
- `tMax` = max tags per photo,
- `l` = average string comparison cost.

### Loading (`leggi_input` + `read_foto`)

- Per photo tag sort/dedup: `O(t_i log t_i * l)`
- Total loading: `O(T + sum_i t_i log t_i * l)`
- Space: `O(T * l)` for stored strings + pointers.

### `analizza_foto`

- Time: `O(nf)`
- Space: `O(tMax)` histogram

### `analizza_tag`

- Collect + sort all tags: `O(T log T * l)`
- Linear compression: `O(T * l)`
- Space: `O(T)` temporary pointers + `O(nt * l)` distinct tags

### Vertical Pair Evaluation

- Each pair uses linear common-count: `O(tMax * l)`
- All vertical pairs: `O(nv^2 * tMax * l)`

### Slide Sequencing (greedy)

- Candidate checks: `O(ns^2)` transitions
- Per transition: `O(tMax * l)` in practice
- Total: `O(ns^2 * tMax * l)`

### Cycle-Cut

- Uses cached edge metrics; computes only closing edge once.
- Time: `O(ns + tMax * l)`
- Space: `O(ns)`

## Engineering Highlights

- Modular design with clear separation of concerns (`foto`, `slide`, `interesse`, orchestration in `main`).
- Set operations implemented on sorted tag lists with two-pointer scans.
- Deterministic tie-breaking for reproducible slideshow ordering.
- Explicit dynamic memory management with dedicated cleanup functions.

## Notes

- This is still a greedy heuristic: no claim of global optimality.
- Output quality can vary by instance; exact optimality would require stronger search/approximation techniques.
