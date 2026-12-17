#pragma once
#include "font8x8_basic.h"
#include <cstdint>

// Original public-domain 8x8 glyphs with two extra rows for Czech accents.
// Immutable glyphs stay in flash; no font cache or second framebuffer.
namespace lcd_font {
inline constexpr int Height=10;
inline uint32_t next(const char *&p) {
    auto c=static_cast<uint8_t>(*p++);
    if(c<128) return c;
    if(c>=0xc2 && c<=0xdf && *p && (static_cast<uint8_t>(*p)&0xc0)==0x80)
        return ((c&31u)<<6) | (static_cast<uint8_t>(*p++)&63u);
    return '?';
}
inline unsigned length(const char *p) { unsigned n=0; while(*p) { next(p); ++n; } return n; }
struct Accent { uint32_t code; char base; uint8_t mark; };
inline constexpr Accent accents[]={
    {0xe1,'a',1},{0x10d,'c',2},{0x10f,'d',2},{0xe9,'e',1},{0x11b,'e',2},
    {0xed,'i',1},{0x148,'n',2},{0xf3,'o',1},{0x159,'r',2},{0x161,'s',2},
    {0x165,'t',2},{0xfa,'u',1},{0x16f,'u',3},{0xfd,'y',1},{0x17e,'z',2},
    {0xc1,'A',1},{0x10c,'C',2},{0x10e,'D',2},{0xc9,'E',1},{0x11a,'E',2},
    {0xcd,'I',1},{0x147,'N',2},{0xd3,'O',1},{0x158,'R',2},{0x160,'S',2},
    {0x164,'T',2},{0xda,'U',1},{0x16e,'U',3},{0xdd,'Y',1},{0x17d,'Z',2}
};
inline uint8_t row(uint32_t c,int y) {
    if(y<0 || y>=Height) return 0;
    if(c==0xb0) { constexpr uint8_t degree[]={0,0,6,9,9,6,0,0,0,0}; return degree[y]; }
    uint8_t mark=0;
    if(c>=128) {
        for(const auto &a:accents) if(a.code==c) { c=static_cast<unsigned char>(a.base); mark=a.mark; break; }
        if(c>=128) c='?';
    }
    if(y<2) {
        if(mark==1) return y==0?0x10:0x08;
        if(mark==2) return y==0?0x14:0x08;
        if(mark==3) return y==0?0x0c:0x12;
        return 0;
    }
    return static_cast<uint8_t>(font8x8_basic[c][y-2]);
}
inline void decimal(char *s,bool czech) { if(czech) for(;*s;++s) if(*s=='.') *s=','; }
}
