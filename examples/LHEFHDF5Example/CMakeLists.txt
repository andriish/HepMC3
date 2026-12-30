find_package(HDF5 COMPONENTS C)
if(NOT HDF5_FOUND)
  message(STATUS "HepMC3 examples: HDF5 not found, LHEFHDF5 example disabled.")
  return()
endif()
# CMake provides this target since 3.19
if(NOT TARGET HDF5::HDF5)
  add_library(HDF5::HDF5 INTERFACE IMPORTED)
  set_target_properties(HDF5::HDF5 PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${HDF5_INCLUDE_DIRS}"
    INTERFACE_COMPILE_DEFINITIONS "${HDF5_DEFINITIONS}"
    INTERFACE_LINK_LIBRARIES "${HDF5_LIBRARIES}")
endif()

# HighFive (a header-only C++ interface to HDF5) is bundled.
add_executable(LHEFHDF5_example.exe LHEFHDF5_example.cc)
target_include_directories(LHEFHDF5_example.exe PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(LHEFHDF5_example.exe PRIVATE HepMC3::HepMC3 HDF5::HDF5)
set_target_properties(LHEFHDF5_example.exe PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/outputs/${CMAKE_INSTALL_BINDIR}/$<0:>)

# installs
if(USE_INSTALLED_HEPMC3)
  install(TARGETS LHEFHDF5_example.exe DESTINATION ${CMAKE_INSTALL_BINDIR})
  install(FILES LHEFHDF5_example.lhe LHEFHDF5_example.hdf5 DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
