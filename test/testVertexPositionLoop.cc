// -*- C++ -*-
//
// This file is part of HepMC
// Copyright (C) 2014-2026 The HepMC collaboration (see AUTHORS for details)
//
// -- Purpose: Verifies the position of the vertices without position that form a loop.
//
#include <iostream>
#include <memory>

#include "HepMC3/GenEvent.h"
#include "HepMC3/GenParticle.h"
#include "HepMC3/GenVertex.h"
using namespace HepMC3;
int main()
{
    const FourVector event_position(1, 2, 3, 4);
    GenEvent evt;
    evt.shift_position_to(event_position);

    GenVertexPtr v1 = std::make_shared<GenVertex>();
    GenVertexPtr v2 = std::make_shared<GenVertex>();
    GenParticlePtr p1 = std::make_shared<GenParticle>(FourVector(0, 0, 1, 1), 21, 2);
    GenParticlePtr p2 = std::make_shared<GenParticle>(FourVector(0, 0, 1, 1), 21, 2);
    v1->add_particle_out(p1);
    v2->add_particle_in(p1);
    v2->add_particle_out(p2);
    v1->add_particle_in(p2);
    evt.add_vertex(v1);
    evt.add_vertex(v2);

    const FourVector position = p1->production_vertex()->position();
    if (position != event_position) {
        std::cerr << "Wrong position " << position.x() << " " << position.y() << " " << position.z() << " " << position.t() << std::endl;
        return 1;
    }
    return 0;
}
