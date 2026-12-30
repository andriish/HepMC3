// -*- C++ -*-
//
// This file is part of HepMC
// Copyright (C) 2014-2026 The HepMC collaboration (see AUTHORS for details)
//
// -- Purpose: Verifies that a long chain of vertices without position does not lead to a stack overflow.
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

    const FourVector first_position(5, 6, 7, 8);
    GenVertexPtr v = std::make_shared<GenVertex>(first_position);
    v->add_particle_in(std::make_shared<GenParticle>(FourVector(0, 0, 1, 1), 21, 2));
    evt.add_vertex(v);
    for (int i = 1; i < 300000; ++i) {
        GenParticlePtr p = std::make_shared<GenParticle>(FourVector(0, 0, 1, 1), 21, 2);
        GenVertexPtr next = std::make_shared<GenVertex>();
        v->add_particle_out(p);
        next->add_particle_in(p);
        evt.add_vertex(next);
        v = next;
    }
    GenParticlePtr last = std::make_shared<GenParticle>(FourVector(0, 0, 1, 1), 21, 2);
    v->add_particle_out(last);

    const FourVector position = last->production_vertex()->position();
    if (position != first_position) {
        std::cerr << "Wrong position " << position.x() << " " << position.y() << " " << position.z() << " " << position.t() << std::endl;
        return 1;
    }
    return 0;
}
