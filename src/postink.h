#pragma once
// The same embroidered symbols appear on the post and in both maps.
// Color is optional information. Each design has a distinct outline.
static const D postHue[POST_COLORS]={0x5cf0d2,0xff906a,0xaecbff,0xfbea66,0xff9bc8,
                                     0xbbe86e,0xd0a9ff,0x81e3ff,0xf4c397,0xe7f4ff};
static const D postDye[POST_COLORS]={0x097b73,0xb23f35,0x3654a0,0xa76a19,0xa13367,
                                     0x447833,0x693b9b,0x186f99,0x90512e,0x465879};
static const char *const postTone[POST_COLORS]={"TURQUOISE","CORAL","INDIGO","GOLD","ROSE",
                                                "FERN","VIOLET","OCEAN","CEDAR","SLATE"};
static const char *const postIcon[POST_SIGNS]={"HOME","PINE","CAVE","FISH","BELL","BLOOM",
                                               "SPARK","SAIL","SHELL","NOTE","HEART","MOON"};
static const char *const postWay[POST_WAYS]={"HERE","NORTH","EAST","SOUTH","WEST"};
// Row-major 9 by 9 masks with x=0 at the low bit.
static const uint16_t postStitch[POST_SIGNS][9]={
  {16,56,124,238,455,130,186,170,495},
  {16,56,124,56,124,254,511,16,56},
  {56,124,238,455,455,387,387,387,387},
  {0,0,121,255,351,255,121,0,0},
  {16,56,124,108,108,238,511,0,56},
  {16,56,214,495,455,56,208,112,16},
  {16,18,56,124,495,124,56,144,16},
  {16,48,112,244,502,16,511,254,0},
  {0,186,511,341,341,254,214,124,56},
  {496,496,272,272,272,464,495,239,6},
  {0,198,495,511,511,254,124,56,16},
  {60,30,15,263,7,135,399,254,60}
};
