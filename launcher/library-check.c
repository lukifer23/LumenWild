// Compile against the same generated home as the ARM binary.
#define main normal_main
#include "home.c"
#undef main
#undef NDEBUG
#include <assert.h>
int main(int argc,char **argv) {
    if (argc!=3) return 2;
    romRoot=argv[1];
    enum Page p=GAME;
    assert(move(&p,decode(SDL_CONTROLLER_BUTTON_X))==STAY && p==LIBRARY);
    int expected=atoi(argv[2]);
    assert(total==expected && total>0);
    int count=total;
    move(&p,UP);
    assert(selected==total-1);
    move(&p,DOWN);
    assert(selected==0);
    bool nativeSeen[3]={0};
    char cmd[2048];
    for(int i=0;i<count;i++) {
        assert(makeCommand(&games[i],cmd));
        bool doom=games[i].system==NATIVE_DOOM;
        if(doom) {
            int phase=games[i].phase;
            assert(phase>=0 && phase<=2 && !nativeSeen[phase]);
            nativeSeen[phase]=true;
            assert(!strcmp(cmd,doomCommands[phase]));
        }
        else assert(strstr(cmd,platforms[games[i].system].core));
        assert(selected==i);
        assert(move(&p,decode(SDL_CONTROLLER_BUTTON_A))==PLAY_LIBRARY);
        assert(!strcmp(request,cmd));
        if(!doom) assert(strstr(request," --appendconfig /home/player/lumenwild-v2/library.cfg -L "));
        assert(p==LIBRARY && !issue);
        if(getenv("TEKKO_PRINT_REQUESTS")) puts(request);
        libraryDraw();
        if (i==0 || i==count-1) {
            SDL_Surface *s=SDL_CreateRGBSurfaceWithFormatFrom(pixels,WIDTH,HEIGHT,
                    24,WIDTH*3,SDL_PIXELFORMAT_RGB24);
            assert(s && !SDL_SaveBMP(s,i ? "last.bmp" : "first.bmp"));
            SDL_FreeSurface(s);
        }
        move(&p,DOWN);
    }
    int seen=0;
    for(int i=0;i<SYSTEMS;i++) {
        move(&p,RIGHT);
        if(!filter) break;
        for(int j=0;j<total;j++) assert(games[j].system==filter);
        seen+=total;
    }
    assert(!filter && seen==count);
    move(&p,LEFT);
    move(&p,RIGHT);
    assert(!filter);
    move(&p,BACK);
    assert(p==SHELF && !supported(1,"library-2.gba") && !supported(1,"a\nb.gba"));
    printf("PASS %d games, commands, paging, filters, wrap, return\n",total);
    free(games);
}
