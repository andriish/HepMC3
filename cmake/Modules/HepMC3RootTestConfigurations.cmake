# HepMC3RootTestConfigurations.cmake
#
# With MSVC, code built against the debug runtime (/MDd, /MTd) cannot safely
# exchange C++ objects with ROOT built against the release runtime (/MD, /MT),
# and the other way round: loading HepMC3rootIO then fails at DLL
# initialisation. This module works out which build configurations of HepMC3
# match the runtime of the ROOT in use, so that tests using ROOT run only in
# those configurations.
#
#   hepmc3_root_test_configurations(<args_var> <enabled_var>)
#
# <args_var>    is set to the extra add_test() arguments to use, i.e.
#               "CONFIGURATIONS;<cfg>..." for multi-config generators with MSVC,
#               or empty. Requires the add_test(NAME ... COMMAND ...) signature.
# <enabled_var> is set to FALSE when ROOT tests have to be skipped entirely
#               (single-config generator with a mismatching CMAKE_BUILD_TYPE),
#               TRUE otherwise.
#
# Must be called after find_package(ROOT).

function(hepmc3_root_test_configurations args_var enabled_var)
  set(_args "")
  set(_enabled TRUE)
  if(MSVC)
    # Detect ROOT's runtime from its compiler flags; fall back to the
    # configurations of its imported targets.
    set(_root_debug_runtime FALSE)
    if(DEFINED ROOT_CXX_FLAGS AND NOT "${ROOT_CXX_FLAGS}" STREQUAL "")
      if("${ROOT_CXX_FLAGS}" MATCHES "(^| )[-/]M[DT]d( |$)")
        set(_root_debug_runtime TRUE)
      endif()
    elseif(TARGET ROOT::Core)
      get_target_property(_root_cfgs ROOT::Core IMPORTED_CONFIGURATIONS)
      if(_root_cfgs AND "${_root_cfgs}" STREQUAL "DEBUG")
        set(_root_debug_runtime TRUE)
      endif()
    endif()
    if(_root_debug_runtime)
      set(_cfgs Debug)
    else()
      set(_cfgs Release RelWithDebInfo MinSizeRel)
    endif()

    get_property(_multi GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if(_multi)
      set(_args CONFIGURATIONS ${_cfgs})
      message(STATUS "HepMC3 test: tests using ROOT are enabled only for configurations: ${_cfgs}")
    else()
      set(_bt "${CMAKE_BUILD_TYPE}")
      if("${_bt}" STREQUAL "")
        set(_bt Release) # an empty build type uses the release runtime (/MD)
      endif()
      string(TOUPPER "${_bt}" _bt_upper)
      set(_match FALSE)
      foreach(_c ${_cfgs})
        string(TOUPPER "${_c}" _c_upper)
        if(_c_upper STREQUAL _bt_upper)
          set(_match TRUE)
        endif()
      endforeach()
      if(NOT _match)
        set(_enabled FALSE)
        message(STATUS "HepMC3 test: tests using ROOT are disabled: build type '${_bt}' does not match the ROOT runtime (use one of: ${_cfgs})")
      endif()
    endif()
  endif()
  set(${args_var} "${_args}" PARENT_SCOPE)
  set(${enabled_var} ${_enabled} PARENT_SCOPE)
endfunction()
