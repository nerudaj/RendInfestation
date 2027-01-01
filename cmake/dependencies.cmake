include ( "${CMAKE_CURRENT_LIST_DIR}/CPM_0.43.2.cmake" )
include ( "${CMAKE_CURRENT_LIST_DIR}/add-catch.cmake" )

set ( DGM_ENGINE_CORE_LIB_VERSION "rend-infestation" )
set ( CXXOPTS_VERSION "3.3.1" )
set ( FSM_LIB_VERSION "main" )
set ( CATCH2_VERSION "v3.8.0" )
set ( ENTT_VERSION "3.16.0" )

if ( "${CMAKE_SYSTEM_NAME}" STREQUAL "Android" )
	set ( BUILD_SHARED_LIBS ON )
endif()

set ( SFML_STATIC_LIBRARIES ${USE_SFML_TGUI_STATIC_LINKAGE} )
set ( SFML_USE_SYSTEM_DEPS OFF )
set ( SFML_USE_SYSTEM_DEPS_DEFAULT OFF )
CPMAddPackage("gh:SFML/SFML#e4bea241d624a882a7c8fb2886d42e89c78b3a3b" )

set ( DGM_CORE_FETCH_SFML OFF )
CPMAddPackage("gh:nerudaj/dgm-engine-core-lib#${DGM_ENGINE_CORE_LIB_VERSION}")

CPMAddPackage("gh:jarro2783/cxxopts#v${CXXOPTS_VERSION}")
CPMAddPackage("gh:nerudaj/json#v${NLOHMANN_VERSION}")
CPMAddPackage("gh:skypjack/entt@${ENTT_VERSION}")
CPMAddPackage("gh:nerudaj/fsm-lib#${FSM_LIB_VERSION}") 
AddCatch( "${CATCH2_VERSION}" )
