#pragma once
namespace pet {
struct CharacterLayout {int x,y,scale,width,height,preview_y,caption_y,idle_caption_y,bar_y;};
constexpr CharacterLayout character_layout(bool expanded){
 return expanded?CharacterLayout{23,58,352,434,327,400,430,410,468}:
                 CharacterLayout{82,113,256,316,238,355,385,365,416};
}
}
