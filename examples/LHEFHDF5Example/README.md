# LHEF events in the HDF5 format

This example converts parton-level (Les Houches) events from the HDF5 format, also known as LHEH5, to ASCII
LHE (XML) files and back. It works only with the LHE records (`LHEF::HEPRUP` and `LHEF::HEPEUP`), `GenEvent` is not used.

## Usage

There are two converters with the same arguments, one in C++ and one in Python:

```
LHEFHDF5_example.exe <input_file> <output_file>
python3 LHEFHDF5_example.py <input_file> <output_file>
```

The C++ program uses the classes listed below. The Python script uses [pylhe](https://github.com/scikit-hep/pylhe)
(version 2 or later) and does not need HepMC3.

The direction is defined by the format of the input file: HDF5 is converted to ASCII, ASCII is converted to HDF5.
For example:

```
LHEFHDF5_example.exe LHEFHDF5_example.lhe events.hdf5
LHEFHDF5_example.exe events.hdf5 events.lhe
```

`LHEFHDF5_example.lhe` is a good starting point. `LHEFHDF5_example.hdf5` contains the same ten events, created with SHERPA.

## Classes

| Class | Purpose |
|-------|---------|
| `LHEF::ReaderHDF5` | Read LHEF-HDF5 files, implements `LHEF::ReaderBase` |
| `LHEF::WriterHDF5` | Write LHEF-HDF5 files, implements `LHEF::WriterBase` |

Both are in `include/LHEFHDF5.h`. Always call `close()` of the writer: most of the file is written there.

## Building

The HDF5 C library is required; without it the example is skipped. HighFive is bundled in `include/highfive`.

```
cmake -S . -B build -DHEPMC3_BUILD_EXAMPLES=ON
cmake --build build
```

The program is placed in `build/outputs/bin`.

## Comparison of the converters

Both converters should give the same events. To check it, convert a file with both of them, convert the results back
with one of them and compare the text:

```
LHEFHDF5_example.exe LHEFHDF5_example.lhe cpp.hdf5
python3 LHEFHDF5_example.py LHEFHDF5_example.lhe python.hdf5
LHEFHDF5_example.exe cpp.hdf5 cpp.lhe
LHEFHDF5_example.exe python.hdf5 python.lhe
diff cpp.lhe python.lhe
```

## Notes on the format

- The C++ program writes the version 2.0.1 of the format, pylhe writes the version 2.6.0.
- The processes are numbered from 1, in the order of the `procInfo` dataset. The original `LPRUP` codes are not kept.
- The cross-section is `sum(weights)/sum(trials)`, in pb. Unit weights (`IDWTUP` = ±3) are therefore scaled to the
  cross-section when the file is closed; other weights are written unchanged.
- pylhe reads additional weights from ASCII files only if they are listed in `<initrwgt>`. The C++ program lists them as
  `<weightinfo>`, therefore the Python script cannot read its ASCII files with additional weights.
- Event groups (`<eventgroup>`) are not supported.
- The additional datasets for NLO events (`ctevents`, `ctparticles`) are neither read nor written.

## References

- HDF5 format: E. Bothmann et al., *Efficient precision simulation of processes with many-jet final states at the LHC*,
  [arXiv:2309.13154](https://arxiv.org/abs/2309.13154)
- LHE format: J. Alwall et al., *A standard format for Les Houches Event Files*,
  [arXiv:hep-ph/0609017](https://arxiv.org/abs/hep-ph/0609017)
- pylhe: A. P. Neuwirth et al., *pylhe: A Lightweight Python interface to Les Houches Event files*,
  [doi:10.21105/joss.11128](https://doi.org/10.21105/joss.11128), [arXiv:2607.29352](https://arxiv.org/abs/2607.29352)
