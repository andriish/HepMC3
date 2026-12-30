#!/usr/bin/env python3
#
# This file is part of HepMC
# Copyright (C) 2014-2026 The HepMC collaboration (see AUTHORS for details)
#
"""Convert LHEF events from HDF5 to ASCII (XML) or from ASCII to HDF5 with pylhe.

The direction is defined by the format of the input file. This is the same conversion as in LHEFHDF5_example.cc.

pylhe: A. P. Neuwirth et al., https://doi.org/10.21105/joss.11128, https://github.com/scikit-hep/pylhe
"""
import sys

import h5py
import pylhe

# By default pylhe writes fewer digits.
ASCII_FORMAT = pylhe.LHEXMLFormat(
    weights=pylhe.LHEWeightFormat.NONE,
    initinfo="{beamA} {beamB} {energyA:.16e} {energyB:.16e} {PDFgroupA} {PDFgroupB} {PDFsetA} {PDFsetB}"
             " {weightingStrategy} {numProcesses}",
    procinfo="{xSection:.16e} {error:.16e} {unitWeight:.16e} {procId}",
    eventinfo="{nparticles} {pid} {weight:.16e} {scale:.16e} {aqed:.16e} {aqcd:.16e}",
    particle="{id} {status} {mother1} {mother2} {color1} {color2} {px:.16e} {py:.16e} {pz:.16e} {e:.16e} {m:.16e}"
             " {lifetime:.16e} {spin:.16e}")


def hdf5_to_ascii(lhe, output):
    """Write the events to an ASCII file."""
    for process in lhe.init.procInfo:
        # Not present in the ASCII format
        process.npLO = process.npNLO = None

    def events(source):
        for event in source:
            # The number of trials is called "ntries" in the ASCII files
            event.attributes["ntries"] = str(int(float(event.attributes.pop("trials", 1))))
            # pylhe writes the weights with five digits, therefore they are written here
            if event.weights:
                weights = [f"<wgt id='{name}'>{weight:.16e}</wgt>" for name, weight in event.weights.items()]
                event.optional += ["<rwgt>", *weights, "</rwgt>"]
            yield event

    lhe.events = events(lhe.events)
    lhe.tofile(output, ASCII_FORMAT)


def ascii_to_hdf5(lhe, output):
    """Write the events to an HDF5 file."""
    lhe.events = list(lhe.events)
    processes = lhe.init.procInfo
    # The processes are numbered from 1
    numbers = {process.procId: i for i, process in enumerate(processes, 1)}
    for process in processes:
        process.procId = numbers[process.procId]
        process.npLO = max((event.eventinfo.nparticles for event in lhe.events), default=0)
        process.npNLO = -1
    trials = 0
    for event in lhe.events:
        info = event.eventinfo
        info.pid = numbers[info.pid]
        event.attributes["trials"] = event.attributes.pop("ntries", event.attributes.get("trials", "1"))
        trials += float(event.attributes["trials"])
        event.scales.setdefault("fscale", event.scales.get("muf", info.scale))
        event.scales.setdefault("rscale", event.scales.get("mur", info.scale))
    # The cross-section is sum(weights)/sum(trials), therefore unit weights are scaled
    if abs(lhe.init.initInfo.weightingStrategy) == 3 and all(abs(event.eventinfo.weight) == 1 for event in lhe.events):
        total = sum(event.eventinfo.weight for event in lhe.events)
        factor = sum(process.xSection for process in processes) * trials / total if total else 1
        for event in lhe.events:
            event.eventinfo.weight *= factor
            for name in event.weights:
                event.weights[name] *= factor
    lhe.tofile(output, pylhe.HDF5_FORMAT)


def main():
    """Main program"""
    if len(sys.argv) != 3 or sys.argv[1] == sys.argv[2]:
        print(f"Usage: {sys.argv[0]} <input_file> <output_file>")
        print("HDF5 input is converted to ASCII LHE, ASCII LHE input is converted to HDF5.")
        return 1
    lhe = pylhe.LHEFile.fromfile(sys.argv[1])
    if h5py.is_hdf5(sys.argv[1]):
        hdf5_to_ascii(lhe, sys.argv[2])
    else:
        ascii_to_hdf5(lhe, sys.argv[2])
    return 0


if __name__ == "__main__":
    sys.exit(main())
