# mle-core-mlert API pages

This branch holds the GitHub Pages site of the mle-core-mlert public API: an HTML reference and Unix manual pages for each of the runtime, rehearsal and inventor flavors, and a front page to choose between them. Don't edit the generated files. To generate them again, with a checkout of the `master` branch:

```sh
doxygen/generate.sh /path/to/mle-core-mlert
```

The front page is `doxygen/index.html`, the overviews are `doxygen/<flavor>.md`, and the headers of each flavor are listed in `doxygen/<flavor>.cfg`. The pages were generated with Doxygen 1.9.8.
