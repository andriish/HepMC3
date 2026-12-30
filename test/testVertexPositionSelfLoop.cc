// -*- C++ -*-
//
// This file is part of HepMC
// Copyright (C) 2014-2026 The HepMC collaboration (see AUTHORS for details)
//
// -- Purpose: Verifies the position of a vertex with a particle that is produced and ends in this vertex.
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

    GenVertexPtr v = std::make_shared<GenVertex>();
    GenParticlePtr p = std::make_shared<GenParticle>(FourVector(0, 0, 1, 1), 21, 2);
    v->add_particle_out(p);
    v->add_particle_in(p);
    evt.add_vertex(v);

    const FourVector position = p->production_vertex()->position();
    if (position != event_position) {
        std::cerr << "Wrong position " << position.x() << " " << position.y() << " " << position.z() << " " << position.t() << std::endl;
        return 1;
    }
    return 0;
}
