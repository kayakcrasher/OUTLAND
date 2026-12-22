#pragma once
#include "outland/creator/CreatorAssetRegistry.hpp"
namespace outland::game::arcade {
inline void add(creator::CreatorAssetRegistry& registry) {
    struct Piece { const char* key; const char* name; float height; };
    constexpr Piece pieces[]{
        {"row_bakery","Bakehouse",9.76F},{"row_books","Bookseller",12.96F},{"row_repair","Repair shop",9.76F},
        {"bakery","Bakery ground floor",3.6F},{"books","Bookshop ground floor",3.6F},{"repair","Workshop ground floor",3.6F},
        {"flat_bakery","Brick upper floor",3.2F},{"flat_books","Sage upper floor",3.2F},{"flat_repair","Ochre upper floor",3.2F},
        {"roof_red","Clay roof",2.96F},{"roof_slate","Slate roof",2.96F}
    };
    for(const auto& p:pieces)
        registry.add({.id=std::string("arcade_")+p.key,.name=std::string("Market Street - ")+p.name,
            .category=creator::CreatorAssetCategory::Building,
            .model_path=std::string("assets/arcade/")+p.key+".glb",.thumbnail_path="",.footprint={8,8,p.height},
            .placement={},.default_scale=1,.tags={"verda","market","arcade"}});
}
}
