// -*- C++ -*-
//
// This file is part of HepMC
// Copyright (C) 2014-2026 The HepMC collaboration (see AUTHORS for details)
//
/**
 *  @example LHEFHDF5_example.cc
 *  @brief Convert LHEF events from HDF5 to ASCII (XML) or from ASCII to HDF5
 *
 *  The direction is defined by the format of the input file.
 */
#include "LHEFHDF5.h"

#include <fstream>
#include <iostream>
#include <string>

/** Copy all events from the reader to the writer and return their number */
template <class READER, class WRITER>
int convert(READER &reader, WRITER &writer) {
    writer.heprup = reader.heprup;
    writer.init();
    int events = 0;
    while (reader.readEvent()) {
        writer.hepeup = reader.hepeup;
        writer.hepeup.heprup = &writer.heprup;
        writer.writeEvent();
        ++events;
    }
    reader.close();
    return events;
}

/** Main program */
int main(int argc, char **argv) {
    if (argc != 3 || std::string(argv[1]) == argv[2]) {
        std::cout << "Usage: " << argv[0] << " <input_file> <output_file>" << std::endl;
        std::cout << "HDF5 input is converted to ASCII LHE, ASCII LHE input is converted to HDF5." << std::endl;
        return 1;
    }
    const std::string input(argv[1]);
    const std::string output(argv[2]);
    if (!std::ifstream(input)) {
        std::cerr << "Cannot open " << input << std::endl;
        return 2;
    }
    int events = 0;
    if (H5Fis_hdf5(input.c_str()) > 0) {
        LHEF::ReaderHDF5 reader(input);
        if (reader.failed()) {
            std::cerr << "Cannot read LHEF-HDF5 events from " << input << std::endl;
            return 2;
        }
        std::ofstream file(output);
        LHEF::Writer writer(file);
        events = convert(reader, writer);
        writer.close();
        file.close();
        if (!file) {
            std::cerr << "Cannot write " << output << std::endl;
            return 3;
        }
    } else {
        LHEF::Reader reader(input);
        if (reader.failed()) {
            std::cerr << "Cannot read LHE events from " << input << std::endl;
            return 2;
        }
        LHEF::WriterHDF5 writer(output);
        events = convert(reader, writer);
        writer.close();
    }
    std::cout << "Events converted: " << events << std::endl;
    return 0;
}
