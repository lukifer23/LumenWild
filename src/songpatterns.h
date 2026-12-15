#pragma once
// Four short arrangements, each with a call and an answering phrase.
// The strings are step data in the same scale available on the grid.
static const struct {
  const char *name;
  U speed,key,swing;
  const char *part[PARTS];
} songPatterns[]={
  {"LIGHTHOUSE",2,0,0,{
    "1030050040300200" "1030050060043000",
    "0000403000020000" "0000405000000020",
    "1000100040004000" "5000500030001000",
    "1050305010503050" "1050305010523053"}},
  {"MOSS WALK",1,1,2,{
    "0040002050400020" "0060003040200300",
    "3000201000054000" "3000405000402000",
    "1020030040500040" "3020010020400010",
    "1050003050100030" "1050003050102030"}},
  {"SUN EXPRESS",3,2,1,{
    "3004540020340500" "6005300243201000",
    "1030004003020002" "0050004000300020",
    "1100100033003000" "4400405050403000",
    "1080408011804080" "1080408011844023"}},
  {"TIDE POOL",0,3,0,{
    "1060405020300050" "8030604040302000",
    "0000204000403000" "0060005000001000",
    "1000000040000000" "5000000020001000",
    "2000600000300060" "2000600000605020"}}
};
static Song song_example(int i,D revision) {
  Song a={.revision=revision,.pages=2,.speed=songPatterns[i].speed,
          .key=songPatterns[i].key,.swing=songPatterns[i].swing};
  for(int j=0;j<PARTS;j++) for(int t=0;t<SONG_STEPS;t++)
    set_pitch(&a,j,t,songPatterns[i].part[j][t]-'0');
  return a;
}
