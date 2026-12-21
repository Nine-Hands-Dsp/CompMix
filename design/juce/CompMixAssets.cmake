# Données binaires de l'interface (calques, sprites, polices). À inclure depuis le CMakeLists du plugin :
#   include(design/juce/CompMixAssets.cmake)
#   target_link_libraries(<cible_plugin> PRIVATE CompMixDesignAssets)
file(GLOB COMPMIX_DESIGN_PNG   CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/../assets/*.png")
file(GLOB COMPMIX_DESIGN_FONTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/../fonts/*.ttf")
# Espace de noms et en-tête propres : Panel.png, Btn_COMP_*.png et Btn_LIMIT_*.png existent aussi dans design/graph/
juce_add_binary_data(CompMixDesignAssets HEADER_NAME CompMixDesignData.h NAMESPACE CompMixDesignData
                     SOURCES ${COMPMIX_DESIGN_PNG} ${COMPMIX_DESIGN_FONTS})
