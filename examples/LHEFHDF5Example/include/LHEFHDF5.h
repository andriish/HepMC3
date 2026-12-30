// -*- C++ -*-
//
// This file is part of HepMC
// Copyright (C) 2014-2026 The HepMC collaboration (see AUTHORS for details)
//
#ifndef HEPMC3_LHEFHDF5_H
#define HEPMC3_LHEFHDF5_H

#include "HepMC3/LHEF.h"
#include <highfive/H5Attribute.hpp>
#include <highfive/H5DataSet.hpp>
#include <highfive/H5DataSpace.hpp>
#include <highfive/H5File.hpp>
#include <highfive/H5PropertyList.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace LHEF {

/**
 *  @class LHEF::ReaderHDF5
 *  @brief Reads LHE events from HDF5 format files created by SHERPA Output_HDF5
 */
class ReaderHDF5 : public ReaderBase {
public:

    /** @brief Open an LHEF-HDF5 input file. */
    ReaderHDF5(const std::string &filename)
        : m_failed(false), m_next_index(0), m_event_count(0), m_nweights(0) {
        m_file.reset(new HighFive::File(filename, HighFive::File::ReadOnly));
        if (!m_file->exist("events") || !m_file->exist("particles")) {
            m_failed = true;
            return;
        }
        m_events_ds.reset(new HighFive::DataSet(m_file->getDataSet("events")));
        m_particles_ds.reset(new HighFive::DataSet(m_file->getDataSet("particles")));
        auto dims = m_events_ds->getSpace().getDimensions();
        if (!dims.empty()) m_event_count = dims[0];
        auto attr_names = m_events_ds->listAttributeNames();
        if (!attr_names.empty()) {
            std::vector<std::string> enames;
            m_events_ds->getAttribute(attr_names[0]).read(enames);
            if (enames.size() >= 9) m_weight_names.assign(enames.begin() + 9, enames.end());
        }
        if (m_weight_names.empty()) m_weight_names.push_back("NOMINAL");
        m_nweights = m_weight_names.size();
        int beamA = 0, beamB = 0, pdfG1 = 0, pdfG2 = 0, pdfS1 = -1, pdfS2 = -1, weight_strat = 1;
        double energyA = 0.0, energyB = 0.0;
        if (m_file->exist("init")) {
            auto init_ds = m_file->getDataSet("init");
            std::vector<double> idata;
            init_ds.read(idata);
            if (idata.size() >= 10) {
                beamA = static_cast<int>(idata[0]);
                beamB = static_cast<int>(idata[1]);
                energyA = idata[2];
                energyB = idata[3];
                pdfG1 = static_cast<int>(idata[4]);
                pdfG2 = static_cast<int>(idata[5]);
                pdfS1 = static_cast<int>(idata[6]);
                pdfS2 = static_cast<int>(idata[7]);
                weight_strat = static_cast<int>(idata[8]);
            }
        }
        if (m_file->exist("procInfo")) {
            auto proc_ds = m_file->getDataSet("procInfo");
            std::vector<std::vector<double>> pdata;
            proc_ds.read(pdata);
            for (const auto &row : pdata) {
                if (row.size() >= 6) {
                    ProcData p;
                    p.procId = static_cast<int>(row[0]);
                    p.npLO = static_cast<int>(row[1]);
                    p.npNLO = static_cast<int>(row[2]);
                    p.xSection = row[3];
                    p.error = row[4];
                    p.unitWeight = row[5];
                    m_proc_info.push_back(p);
                }
            }
        }
        heprup.IDBMUP = {beamA, beamB};
        heprup.EBMUP = {energyA, energyB};
        heprup.PDFGUP = {pdfG1, pdfG2};
        heprup.PDFSUP = {pdfS1, pdfS2};
        heprup.IDWTUP = weight_strat;
        heprup.NPRUP = static_cast<int>(m_proc_info.size());
        heprup.resize();
        for (std::size_t i = 0; i < m_proc_info.size(); ++i) {
            heprup.LPRUP[i] = m_proc_info[i].procId;
            heprup.XSECUP[i] = m_proc_info[i].xSection;
            heprup.XERRUP[i] = m_proc_info[i].error;
            heprup.XMAXUP[i] = m_proc_info[i].unitWeight;
        }
        heprup.weightinfo.clear();
        // As in the LHEF files, the nominal weight (the first one) is not listed in the weightinfo.
        for (std::size_t i = 1; i < m_weight_names.size(); ++i) {
            LHEF::WeightInfo wi;
            wi.name = m_weight_names[i];
            heprup.weightinfo.push_back(wi);
        }
        hepeup.heprup = &heprup;
    }
    /** @brief Close the reader. */
    ~ReaderHDF5() override = default;

    /** @brief Read the next LHEF event. */
    bool readEvent() override {
        if (m_failed || m_next_index >= m_event_count) {
            m_failed = true;
            return false;
        }
        std::vector<std::vector<double>> erows;
        m_events_ds->select(std::vector<size_t>{m_next_index, 0}, std::vector<size_t>{1, 9 + m_nweights}).read(erows);
        if (erows.empty() || erows[0].size() < 9) {
            m_failed = true;
            return false;
        }
        const auto &erow = erows[0];
        hepeup.heprup = &heprup;
        hepeup.IDPRUP = static_cast<long>(erow[0]);
        hepeup.NUP = static_cast<int>(erow[1]);
        uint64_t start = static_cast<uint64_t>(erow[2]);
        hepeup.ntries = static_cast<int>(erow[3]);
        hepeup.SCALUP = erow[4];
        hepeup.scales = LHEF::Scales(hepeup.SCALUP);
        hepeup.scales.muf = erow[5];
        hepeup.scales.mur = erow[6];
        hepeup.AQEDUP = erow[7];
        hepeup.AQCDUP = erow[8];
        hepeup.XWGTUP = erow.size() > 9 ? erow[9] : 1.0;
        hepeup.resize();
        if (hepeup.NUP > 0) {
            std::vector<std::vector<double>> prows;
            m_particles_ds->select(std::vector<size_t>{static_cast<size_t>(start), 0}, std::vector<size_t>{static_cast<size_t>(hepeup.NUP), 13}).read(prows);
            for (int i = 0; i < hepeup.NUP; ++i) {
                const auto &p = prows[i];
                hepeup.IDUP[i] = static_cast<long>(p[0]);
                hepeup.ISTUP[i] = static_cast<int>(p[1]);
                hepeup.MOTHUP[i] = {static_cast<int>(p[2]), static_cast<int>(p[3])};
                hepeup.ICOLUP[i] = {static_cast<int>(p[4]), static_cast<int>(p[5])};
                hepeup.PUP[i] = {p[6], p[7], p[8], p[9], p[10]};
                hepeup.VTIMUP[i] = p[11];
                hepeup.SPINUP[i] = p[12];
            }
        }
        hepeup.weights.clear();
        for (std::size_t w = 0; w < m_nweights; ++w) {
            if (9 + w < erow.size()) {
                const LHEF::WeightInfo *wi = w > 0 ? &heprup.weightinfo[w - 1] : nullptr;
                hepeup.weights.push_back({erow[9 + w], wi});
            }
        }
        ++m_next_index;
        m_failed = false;
        return true;
    }
    /** @brief Read the next event into a caller-supplied object. */
    bool readEvent(LHEF::HEPEUP &hepe) override {
        if (!readEvent()) return false;
        hepe = hepeup;
        return true;
    }
    /** @brief Alias for readEvent. */
    bool read_event(LHEF::HEPEUP &hepe) { return readEvent(hepe); }

    /** @brief Return run-level LHEF information. */
    const LHEF::HEPRUP &get_heprup() const { return heprup; }

    /** @brief Skip input events. */
    bool skip(const int n) override {
        if (n < 0 || m_failed) return false;
        if (m_next_index >= m_event_count) {
            m_failed = true;
            return false;
        }
        std::size_t remaining = m_event_count - m_next_index;
        if (static_cast<std::size_t>(n) > remaining) {
            m_next_index = m_event_count;
            return false;
        }
        m_next_index += static_cast<std::size_t>(n);
        return true;
    }
    /** @brief Return reader failure state. */
    bool failed() const override { return m_failed; }
    /** @brief Release HDF5 resources. */
    void close() override {
        m_events_ds.reset();
        m_particles_ds.reset();
        m_file.reset();
    }

private:
    /** @brief Reader failure state. */
    bool m_failed = false;
    /** @brief Open HDF5 input file. */
    std::unique_ptr<HighFive::File> m_file;
    /** @brief Event records dataset. */
    std::unique_ptr<HighFive::DataSet> m_events_ds;
    /** @brief Particle records dataset. */
    std::unique_ptr<HighFive::DataSet> m_particles_ds;

    /** @brief Index of the next event to read. */
    std::size_t m_next_index = 0;
    /** @brief Total number of input events. */
    std::size_t m_event_count = 0;
    /** @brief Number of weights in each event row. */
    std::size_t m_nweights = 0;
    /** @brief Names of the event weights. */
    std::vector<std::string> m_weight_names;

    /** @brief Process information stored in the procInfo dataset. */
    struct ProcData {
        /** @brief Process identifier. */
        int procId;
        /** @brief Number of leading-order partons. */
        int npLO;
        /** @brief Number of next-to-leading-order partons. */
        int npNLO;
        /** @brief Process cross section. */
        double xSection;
        /** @brief Cross-section uncertainty. */
        double error;
        /** @brief Unit event weight. */
        double unitWeight;
    };
    /** @brief Process information read from the file. */
    std::vector<ProcData> m_proc_info;
};

/**
 *  @class LHEF::WriterHDF5
 *  @brief Writes LHE events in the HDF5 format of SHERPA Output_HDF5 (version 2.0.1)
 *
 *  Usage: fill heprup and call writeinit(), then fill hepeup and call writeEvent() for
 *  every event. The cross-sections in heprup can be updated until close() is called.
 *
 *  Conventions of the format:
 *  - Processes are identified by their position (starting from 1) in the "procInfo" dataset,
 *    therefore the original LPRUP codes are not preserved.
 *  - The cross-section is given by sum(weights)/sum(trials). If |IDWTUP|=3 and all the nominal weights
 *    are +1 or -1, or if normalize_weights() was called, the weights are multiplied by a common factor,
 *    so that this ratio is equal to the sum of XSECUP. Otherwise the weights are written as they are.
 *  - The readers may load npLO particles per event, so the "particles" dataset is padded at the end.
 */
class WriterHDF5 : public WriterBase {
public:
    /** @brief Create an LHEF-HDF5 output file, an existing file is overwritten. */
    explicit WriterHDF5(const std::string &filename)
        : m_file(new HighFive::File(filename, HighFive::File::Truncate)) {}
    /** @brief Close the writer. Call close() explicitly to be able to handle the errors. */
    ~WriterHDF5() override { close(); }
    WriterHDF5(const WriterHDF5 &) = delete;
    WriterHDF5 &operator=(const WriterHDF5 &) = delete;

    /** @brief Create the particles dataset. The other datasets are written in close(). */
    void init() override {
        if (!m_file || m_particles_ds) throw std::runtime_error("WriterHDF5::init: the file is closed or already initialized.");
        HighFive::DataSetCreateProps props;
        props.add(HighFive::Chunking(std::vector<hsize_t>{m_flush_rows, m_particle_columns}));
        const HighFive::DataSpace space({0, m_particle_columns}, {HighFive::DataSpace::UNLIMITED, m_particle_columns});
        m_particles_ds.reset(new HighFive::DataSet(m_file->createDataSet<double>("particles", space, props)));
        m_particles_ds->createAttribute("properties", std::vector<std::string>{
            "id", "status", "mother1", "mother2", "color1", "color2", "px", "py", "pz", "e", "m", "lifetime", "spin"});
    }

    /** @brief Normalize the weights to the cross-section in close(), also if they are not unit weights. */
    void normalize_weights() { m_normalize = true; }

    using WriterBase::writeEvent;
    /** @brief Write the current event. */
    void writeEvent() override {
        if (!m_particles_ds) throw std::runtime_error("WriterHDF5::writeEvent: the writer is not initialized.");
        if (hepeup.isGroup) throw std::runtime_error("WriterHDF5::writeEvent: event groups are not supported.");
        const auto process = std::find(heprup.LPRUP.begin(), heprup.LPRUP.end(), hepeup.IDPRUP);
        if (process == heprup.LPRUP.end()) throw std::runtime_error("WriterHDF5::writeEvent: IDPRUP is not listed in LPRUP.");
        const std::size_t process_index = process - heprup.LPRUP.begin();
        const std::size_t nweights = std::max<std::size_t>(1, hepeup.weights.size());
        if (m_event_count == 0) set_weight_names(nweights);
        if (nweights != m_weight_names.size()) throw std::runtime_error("WriterHDF5::writeEvent: the number of weights has changed.");

        const double muf = hepeup.scales.muf > 0 ? hepeup.scales.muf : hepeup.SCALUP;
        const double mur = hepeup.scales.mur > 0 ? hepeup.scales.mur : hepeup.SCALUP;
        const std::size_t start = m_particle_count + m_particle_buffer.size() / m_particle_columns;
        for (const double value : {static_cast<double>(process_index + 1), static_cast<double>(hepeup.NUP),
                                   static_cast<double>(start), static_cast<double>(hepeup.ntries),
                                   hepeup.SCALUP, muf, mur, hepeup.AQEDUP, hepeup.AQCDUP}) m_events.push_back(value);
        if (hepeup.weights.empty()) m_events.push_back(hepeup.XWGTUP);
        for (const auto &weight : hepeup.weights) m_events.push_back(weight.first);
        const double nominal = m_events[m_events.size() - nweights];
        if (std::abs(nominal) != 1.0) m_unit_weights = false;
        m_sum_weights += nominal;
        m_sum_trials += hepeup.ntries;

        for (int i = 0; i < hepeup.NUP; ++i) {
            for (const double value : {static_cast<double>(hepeup.IDUP[i]), static_cast<double>(hepeup.ISTUP[i]),
                                       static_cast<double>(hepeup.MOTHUP[i].first), static_cast<double>(hepeup.MOTHUP[i].second),
                                       static_cast<double>(hepeup.ICOLUP[i].first), static_cast<double>(hepeup.ICOLUP[i].second),
                                       hepeup.PUP[i][0], hepeup.PUP[i][1], hepeup.PUP[i][2], hepeup.PUP[i][3], hepeup.PUP[i][4],
                                       hepeup.VTIMUP[i], hepeup.SPINUP[i]}) m_particle_buffer.push_back(value);
        }
        m_max_particles = std::max(m_max_particles, static_cast<std::size_t>(hepeup.NUP));
        ++m_event_count;
        if (m_particle_buffer.size() >= m_flush_rows * m_particle_columns) write_particles(*m_particles_ds);
    }

    /** @brief Write the event and run information and close the file. */
    void close() override {
        if (!m_file) return;
        // Release the file even if writing fails.
        const std::unique_ptr<HighFive::File> file(std::move(m_file));
        const std::unique_ptr<HighFive::DataSet> particles(std::move(m_particles_ds));
        if (!particles) return;
        write_particles(*particles);
        particles->resize({m_event_count * m_max_particles, m_particle_columns});

        if (m_event_count == 0) set_weight_names(1);
        const std::size_t event_columns = m_event_columns + m_weight_names.size();
        if ((m_normalize || (std::abs(heprup.IDWTUP) == 3 && m_unit_weights)) && m_sum_weights != 0.0) {
            double cross_section = 0.0;
            for (const double xsec : heprup.XSECUP) cross_section += xsec;
            const double factor = cross_section * m_sum_trials / m_sum_weights;
            for (std::size_t i = 0; i < m_events.size(); ++i)
                if (i % event_columns >= m_event_columns) m_events[i] *= factor;
        }
        std::vector<std::string> event_names{"pid", "nparticles", "start", "trials", "scale", "fscale", "rscale", "aqed", "aqcd"};
        event_names.insert(event_names.end(), m_weight_names.begin(), m_weight_names.end());
        write_table(*file, "events", {m_event_count, event_columns}, m_events, "events", event_names);

        const std::vector<double> init{
            static_cast<double>(heprup.IDBMUP.first), static_cast<double>(heprup.IDBMUP.second),
            heprup.EBMUP.first, heprup.EBMUP.second,
            static_cast<double>(heprup.PDFGUP.first), static_cast<double>(heprup.PDFGUP.second),
            static_cast<double>(heprup.PDFSUP.first), static_cast<double>(heprup.PDFSUP.second),
            static_cast<double>(heprup.IDWTUP), static_cast<double>(heprup.NPRUP)};
        write_table(*file, "init", {init.size()}, init, "properties",
                    {"beamA", "beamB", "energyA", "energyB", "PDFgroupA", "PDFgroupB", "PDFsetA", "PDFsetB", "weightingStrategy", "numProcesses"});

        std::vector<double> processes;
        for (int i = 0; i < heprup.NPRUP; ++i)
            for (const double value : {static_cast<double>(i + 1), static_cast<double>(m_max_particles), -1.0,
                                       heprup.XSECUP[i], heprup.XERRUP[i], heprup.XMAXUP[i]}) processes.push_back(value);
        write_table(*file, "procInfo", {static_cast<std::size_t>(heprup.NPRUP), 6}, processes, "properties",
                    {"procId", "npLO", "npNLO", "xSection", "error", "unitWeight"});
        file->createDataSet("version", std::vector<int>{2, 0, 1});
    }

private:
    /** @brief Number of columns of the particles dataset. */
    static constexpr std::size_t m_particle_columns = 13;
    /** @brief Number of columns of the events dataset before the weights. */
    static constexpr std::size_t m_event_columns = 9;
    /** @brief Number of particles kept in memory before writing. */
    static constexpr std::size_t m_flush_rows = 8192;

    /** @brief Set the names of the weights, the first one is the nominal weight. */
    void set_weight_names(const std::size_t nweights) {
        m_weight_names.clear();
        // LHEF files do not list the nominal weight in the weightinfo.
        if (nweights != heprup.weightinfo.size()) m_weight_names.push_back("NOMINAL");
        if (nweights > 1 || m_weight_names.empty())
            for (const auto &info : heprup.weightinfo) m_weight_names.push_back(info.name);
        if (nweights != m_weight_names.size()) throw std::runtime_error("WriterHDF5: the weights do not match the weightinfo.");
    }

    /** @brief Append the buffered particles to the dataset. */
    void write_particles(HighFive::DataSet &dataset) {
        const std::size_t rows = m_particle_buffer.size() / m_particle_columns;
        if (rows == 0) return;
        dataset.resize({m_particle_count + rows, m_particle_columns});
        dataset.select({m_particle_count, 0}, {rows, m_particle_columns}).write_raw(m_particle_buffer.data());
        m_particle_count += rows;
        m_particle_buffer.clear();
    }

    /** @brief Write a table of numbers with the names of the columns. */
    static void write_table(HighFive::File &file, const std::string &name, const std::vector<std::size_t> &dimensions,
                            const std::vector<double> &data, const std::string &attribute, const std::vector<std::string> &columns) {
        HighFive::DataSet dataset = file.createDataSet<double>(name, HighFive::DataSpace(dimensions));
        if (!data.empty()) dataset.write_raw(data.data());
        dataset.createAttribute(attribute, columns);
    }

    /** @brief Open HDF5 output file. */
    std::unique_ptr<HighFive::File> m_file;
    /** @brief Particle records dataset. */
    std::unique_ptr<HighFive::DataSet> m_particles_ds;
    /** @brief Particles to be written. */
    std::vector<double> m_particle_buffer;
    /** @brief Number of particles in the file. */
    std::size_t m_particle_count = 0;
    /** @brief Largest number of particles in an event. */
    std::size_t m_max_particles = 0;
    /** @brief Event records, kept in memory as the weight normalization is known only at the end. */
    std::vector<double> m_events;
    /** @brief Number of events. */
    std::size_t m_event_count = 0;
    /** @brief Flag to normalize the weights to the cross-section. */
    bool m_normalize = false;
    /** @brief True if all the nominal weights are +1 or -1. */
    bool m_unit_weights = true;
    /** @brief Sum of the nominal weights. */
    double m_sum_weights = 0.0;
    /** @brief Sum of the trials. */
    double m_sum_trials = 0.0;
    /** @brief Names of the event weights. */
    std::vector<std::string> m_weight_names;
};

} // namespace LHEF

#endif
