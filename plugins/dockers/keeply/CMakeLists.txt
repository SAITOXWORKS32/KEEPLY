# KEEPLY - native manga module (Clip Studio Paint inspired docker + settings).
# Stroke engine pieces (KeeplyMangaConfig / KeeplyMouseAssist) live in
# libs/ui/keeply and are compiled into kritaui, so the freehand tool can use them.

set(KRITA_KEEPLY_SOURCES
    KeeplyStudioPlugin.cpp
    KeeplyStudioDocker.cpp
)

kis_add_library(kritakeeply MODULE ${KRITA_KEEPLY_SOURCES})

target_link_libraries(kritakeeply PRIVATE kritaui)

install(TARGETS kritakeeply DESTINATION ${KRITA_PLUGIN_INSTALL_DIR})
install(FILES keeply.action DESTINATION ${KDE_INSTALL_DATADIR}/krita/actions)

target_include_directories(kritakeeply PRIVATE
    ${CMAKE_SOURCE_DIR}/libs/ui
    ${CMAKE_SOURCE_DIR}/libs/ui/keeply
)
