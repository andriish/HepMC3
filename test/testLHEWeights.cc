// -*- C++ -*-
//
// This file is part of HepMC
// Copyright (C) 2014-2026 The HepMC collaboration (see AUTHORS for details)
//
// -- Purpose: Verifies LHEF reader behaviour in case of duplicated weight names
//
#include "HepMC3/LHEFAttributes.h"
#include "HepMC3/LHEF.h"
#include <memory>
#include <sstream>

const std::string rawevent1 = R"(<LesHouchesEvents version="3.0">
<init>
     2212     2212           6500           6500    0    0 303600 303600    3    1
              1            0.1              1      1
<initrwgt>
<weight id="muR=3.0"/>
</initrwgt>
</init>
<event>
    4      1              1         91.188      0.0078125          0.118
        2 -1    0    0  501    0              0              0         45.594         45.594              0 0 9
       -2 -1    0    0    0  501              0              0        -45.594         45.594              0 0 9
      -11  1    1    2    0    0              0         45.594              0         45.594              0 0 9
       11  1    1    2    0    0              0        -45.594              0         45.594              0 0 9
<rwgt>
<wgt id="muR=3.0">1.9</wgt>
</rwgt>
</event>
</LesHouchesEvents>
)";

const std::string rawevent2 = R"(<LesHouchesEvents version="3.0">
<init>
     2212     2212           6500           6500    0    0 303600 303600    3    1
              1            0.1              1      1
<initrwgt>
<weight id="muR=2.0"/>
<weight id="muR=2.0"/>
<weight id="muR=2.0"/>
<weight id="muR=1.0"/>
</initrwgt>
</init>
<event>
    4      1              1         91.188      0.0078125          0.118
        2 -1    0    0  501    0              0              0         45.594         45.594              0 0 9
       -2 -1    0    0    0  501              0              0        -45.594         45.594              0 0 9
      -11  1    1    2    0    0              0         45.594              0         45.594              0 0 9
       11  1    1    2    0    0              0        -45.594              0         45.594              0 0 9
<rwgt>
<wgt id="muR=3.0">1.9</wgt>
</rwgt>
</event>
</LesHouchesEvents>
)";

const std::string rawevent3 = R"(<LesHouchesEvents version="3.0">
<init>
     2212     2212           6500           6500    0    0 303600 303600    3    1
              1            0.1              1      1
<initrwgt>
<weight id="muR=2.0"/>
<weight id="muR=2.0"/>
<weight id="muR=2.0"/>
<weight id="muR=1.0"/>
</initrwgt>
</init>
<event>
    4      1              1         91.188      0.0078125          0.118
        2 -1    0    0  501    0              0              0         45.594         45.594              0 0 9
       -2 -1    0    0    0  501              0              0        -45.594         45.594              0 0 9
      -11  1    1    2    0    0              0         45.594              0         45.594              0 0 9
       11  1    1    2    0    0              0        -45.594              0         45.594              0 0 9
<rwgt>
<wgt id="muR=1.0">1.9</wgt>
</rwgt>
</event>
</LesHouchesEvents>
)";


using namespace HepMC3;
bool read(const std::string name)
{
    LHEF::Reader reader(name.c_str());
    std::shared_ptr<HEPRUPAttribute> hepr = std::make_shared<HEPRUPAttribute>();
    hepr->heprup = reader.heprup;
    auto res = reader.readEvent();
    std::shared_ptr<HEPEUPAttribute> hepe = std::make_shared<HEPEUPAttribute>();
    hepe->hepeup = reader.hepeup; 
    std::cout<<res << " " << hepe->hepeup.weights.size() << " " <<hepr->heprup.weightinfo.size()<<"\n";   
    return res;
}	

int main()
{
    std::ofstream file("testLHEWeights1.lhe");
    file << rawevent1;
    file.close();
    read("testLHEWeights1.lhe");
    std::ofstream file2("testLHEWeights2.lhe");
    file2 << rawevent2;
    file2.close();
    read("testLHEWeights2.lhe");
    std::ofstream file3("testLHEWeights3.lhe");
    file3 << rawevent3;
    file3.close();
    read("testLHEWeights3.lhe");
    return 0;
}
