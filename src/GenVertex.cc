// -*- C++ -*-
//
// This file is part of HepMC
// Copyright (C) 2014-2023 The HepMC collaboration (see AUTHORS for details)
//
/**
 *  @file GenVertex.cc
 *  @brief Implementation of \b class GenVertex
 *
 */
#include <algorithm> // std::remove
#include <vector>

#include "HepMC3/Attribute.h"
#include "HepMC3/GenEvent.h"
#include "HepMC3/GenParticle.h"
#include "HepMC3/GenVertex.h"
#include "HepMC3/Setup.h"

namespace HepMC3 {


GenVertex::GenVertex(const FourVector& pos):
    m_event(nullptr),
    m_id(0) {
    m_data.status   = 0;
    m_data.position = pos;
}

GenVertex::GenVertex(const GenVertexData &dat):
    m_event(nullptr),
    m_id(0),
    m_data(dat) {
}


void GenVertex::add_particle_in(GenParticlePtr p) {
    if (!p) return;

    // Avoid duplicates
    if (std::find(particles_in().begin(), particles_in().end(), p) != particles_in().end()) return;

    m_particles_in.emplace_back(p);

    if ( p->end_vertex() ) p->end_vertex()->remove_particle_in(p);

    p->m_end_vertex = shared_from_this();

    if (m_event) m_event->add_particle(p);
}


void GenVertex::add_particle_out(GenParticlePtr p) {
    if (!p) return;

    // Avoid duplicates
    if (std::find(particles_out().begin(), particles_out().end(), p) != particles_out().end()) return;

    m_particles_out.emplace_back(p);

    if ( p->production_vertex() ) p->production_vertex()->remove_particle_out(p);

    p->m_production_vertex = shared_from_this();

    if (m_event) m_event->add_particle(p);
}

void GenVertex::remove_particle_in(GenParticlePtr p) {
    if (!p) return;
    if (std::find(m_particles_in.begin(), m_particles_in.end(), p) == m_particles_in.end()) return;
    p->m_end_vertex.reset();
    m_particles_in.erase(std::remove(m_particles_in.begin(), m_particles_in.end(), p), m_particles_in.end());
}


void GenVertex::remove_particle_out(GenParticlePtr p) {
    if (!p) return;
    if (std::find(m_particles_out.begin(), m_particles_out.end(), p) == m_particles_out.end()) return;
    p->m_production_vertex.reset();
    m_particles_out.erase(std::remove(m_particles_out.begin(), m_particles_out.end(), p), m_particles_out.end());
}

const std::vector<ConstGenParticlePtr>& GenVertex::particles_in()const {
    return *(reinterpret_cast<const std::vector<ConstGenParticlePtr>*>(&m_particles_in));
}

const std::vector<ConstGenParticlePtr>& GenVertex::particles_out()const {
    return *(reinterpret_cast<const std::vector<ConstGenParticlePtr>*>(&m_particles_out));
}

const FourVector& GenVertex::position() const {
    if ( has_set_position() ) return m_data.position;

    // No position information - look at event and/or search ancestors
    if ( !parent_event() ) return FourVector::ZERO_VECTOR();

    const std::shared_ptr<IntAttribute> cycles = parent_event()->attribute<IntAttribute>("cycles");
    if ( cycles && cycles->value() != 0 ) return parent_event()->event_pos();

    // The search is not recursive, as the chain of the ancestors can be very long
    std::vector<bool> visited(parent_event()->vertices().size() + 1);
    ConstGenVertexPtr current = shared_from_this();
    while ( current ) {
        if ( current->has_set_position() ) return current->m_data.position;
        // The ids can be used only for the vertices of the same event
        if ( current->parent_event() != parent_event() ) break;
        const std::size_t index = -current->id();
        if ( visited[index] ) {
            HEPMC3_WARNING_LEVEL(300,"GenVertex::position: the vertex " << id() << " has no position and its ancestors form a loop. The position of the event is used.")
            break;
        }
        visited[index] = true;
        ConstGenVertexPtr ancestor;
        for (const auto& p: current->particles_in()) {
            ancestor = p->production_vertex();
            if ( ancestor ) break;
        }
        current = ancestor;
    }
    return parent_event()->event_pos();
}

void GenVertex::set_position(const FourVector& new_pos) {
    m_data.position = new_pos;
}

bool GenVertex::add_attribute(const std::string& name, std::shared_ptr<Attribute> att) {
    if ( !parent_event() ) return false;
    parent_event()->add_attribute(name, att, id());
    return true;
}

void GenVertex::remove_attribute(const std::string& name) {
    if ( parent_event() ) parent_event()->remove_attribute(name, id());
}

std::string GenVertex::attribute_as_string(const std::string& name) const {
    return parent_event() ? parent_event()->attribute_as_string(name, id()) : std::string();
}

std::vector<std::string> GenVertex::attribute_names() const {
    if ( parent_event() ) return parent_event()->attribute_names(id());

    return {};
}

} // namespace HepMC3
