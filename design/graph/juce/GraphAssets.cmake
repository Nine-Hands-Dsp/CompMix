# Données binaires de l'extension Graph (calques, sprites, polices). À inclure depuis le CMakeLists du plugin :
#   include(design/graph/juce/GraphAssets.cmake)
#   target_link_libraries(<cible_plugin> PRIVATE CompMixGraphDesignAssets)
file(GLOB COMPMIX_GRAPH_PNG   CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/../assets/*.png")
# Polices Orbitron : celles de design/fonts (cible CompMixDesignAssets)
juce_add_binary_data(CompMixGraphDesignAssets HEADER_NAME CompMixGraphData.h NAMESPACE CompMixGraphData
                     SOURCES ${COMPMIX_GRAPH_PNG})
# Attention : si le design CompMix principal (design/) est aussi compilé en binary data dans la même cible, les noms de fichiers
# Panel.png, Btn_COMP_*.png, Btn_LIMIT_*.png existent des deux côtés : utiliser deux cibles distinctes (comme ci-dessus).
