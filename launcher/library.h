// The launcher never evaluates file names. appctl accepts a shell string,
// so delimit the literal ROM path and escape embedded apostrophes.
#include <dirent.h>
#include <strings.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <spawn.h>
#include <errno.h>
#include "glyphs.h"

static const struct Platform {
    const char *label, *dir, *extensions, *core;
} platforms[] = {
    {"ALL","", "", ""},
    {"GBA","gba",".gba", "mgba"},
    {"GB","gb",".gb", "gambatte"},
    {"GBC","gbc",".gbc", "gambatte"},
    {"SNES","snes",".sfc .smc", "snes9x2005"},
    {"PSP","psp",".cso .iso .pbp", "ppsspp"},
    {"PS1","psx",".chd .pbp .cue", "pcsx_rearmed"},
    {"NATIVE",NULL,NULL,NULL}
};
enum { SYSTEMS = sizeof platforms / sizeof platforms[0], NATIVE_DOOM=SYSTEMS-1, ROWS=8 };
struct Cartridge { int system, phase; char name[256]; };
static struct Cartridge *games;
static size_t capacity;
static int total, selected, filter;
static const char *issue;
static const char *romRoot="/home/player/roms";
static int byName(const void *a, const void *b) {
    const struct Cartridge *x=a, *y=b;
    int cmp=strcasecmp(x->name,y->name);
    return cmp ? cmp : x->system-y->system;
}
static bool supported(int id, const char *name) {
    const char *ext=strrchr(name,'.');
    if(!ext || name[0]=='.' || !strcasecmp(name,"library-2.gba") ||
       !strcasecmp(name,"barrelwing-sky-sprint.gba") || strlen(name)>=256) return false;
    for(const unsigned char *p=(const unsigned char*)name; *p; ++p)
        if(*p<32 || *p==127 || *p=='/') return false;
    for(const char *p=platforms[id].extensions; *p;) {
        size_t n=strcspn(p," ");
        if(strlen(ext)==n && !strncasecmp(ext,p,n)) return true;
        p+=n;
        if(*p) ++p;
    }
    return false;
}
static bool regular(const char *path) {
    struct stat sb;
    return !lstat(path,&sb) && S_ISREG(sb.st_mode) && sb.st_size>0;
}
#include "doom.h"
static bool addGame(int system,const char *name) {
    if((size_t)total==capacity) {
        size_t size=capacity ? capacity*2 : 64;
        struct Cartridge *next=realloc(games,size*sizeof(*next));
        if(!next) { issue="OUT OF MEMORY"; return false; }
        games=next;
        capacity=size;
    }
    games[total].system=system;
    games[total].phase=0;
    strcpy(games[total++].name,name);
    return true;
}
static void scan(int system) {
    total=selected=0;
    filter=system;
    issue=NULL;
    for(int i=1;i<SYSTEMS;i++) {
        if(filter && filter!=i) continue;
        if(i==NATIVE_DOOM) {
            struct DoomGame g=findDoom(0);
            if(g.episodes) addGame(i,g.episodes==1 ? "Doom (Shareware)" :
                                    g.episodes==4 ? "The Ultimate Doom" : "Doom");
            for(int phase=1;phase<=3;phase++) {
                if(!findDoom(phase).episodes) continue;
                if(!addGame(i,phase==3 ? "FreeDM" : phase==1 ? "Freedoom Phase 1" : "Freedoom Phase 2")) return;
                games[total-1].phase=phase;
            }
            continue;
        }
        char dir[768];
        snprintf(dir,sizeof dir,"%s/%s",romRoot,platforms[i].dir);
        DIR *stream=opendir(dir);
        if(!stream) continue;
        struct dirent *e;
        while((e=readdir(stream))) {
            if(!supported(i,e->d_name)) continue;
            char path[1100];
            snprintf(path,sizeof path,"%s/%s",dir,e->d_name);
            if(!regular(path)) continue;
            if(!addGame(i,e->d_name)) { closedir(stream); return; }
        }
        closedir(stream);
    }
    if(total) qsort(games,total,sizeof(*games),byName);
}
static bool makeCommand(const struct Cartridge *g, char cmd[2048]) {
    if(g->system==NATIVE_DOOM) {
        if(!findDoom(g->phase).episodes) return false;
        strcpy(cmd,doomCommands[g->phase]);
        return true;
    }
    const struct Platform *p=&platforms[g->system];
    char path[1100];
    if(!supported(g->system,g->name) ||
       snprintf(path,sizeof path,"%s/%s/%s",romRoot,p->dir,g->name)>=(int)sizeof path ||
       !regular(path)) return false;
    int n=snprintf(cmd,2048,"/usr/bin/retroarch --appendconfig "
                   "/home/player/lumenwild-v2/library.cfg -L /usr/lib/libretro/%s_libretro.so '",
                   p->core);
    for(const char *s=path;*s;++s) {
        if(n>=2042 || *s=='\n' || *s=='\r') return false;
        if(*s=='\'') { memcpy(cmd+n,"'\\''",4); n+=4; }
        else cmd[n++]=*s;
    }
    cmd[n++]='\'';
    cmd[n]=0;
    return true;
}
extern char **environ;
// Keep the request alive through SDL teardown. Only appctl starts the game.
static char request[2048];
static void launchGame(void) {
    char *args[]={"doas","/usr/local/bin/appctl","launch-application",request,NULL};
    pid_t child;
    int status;
    fprintf(stderr,"Library request: %s\n",request);
    int error=posix_spawnp(&child,"doas",NULL,NULL,args,environ);
    if(error) {
        fprintf(stderr,"Library doas: %s\n",strerror(error));
        issue="CANNOT START DOAS";
        return;
    }
    while(waitpid(child,&status,0)<0) if(errno!=EINTR) {
        perror("Library waitpid");
        issue="LAUNCH STATUS UNKNOWN";
        return;
    }
    if(!WIFEXITED(status) || WEXITSTATUS(status)) {
        fprintf(stderr,"Library appctl status: %d\n",status);
        issue="LAUNCH REQUEST FAILED";
        return;
    }
    // On success the supervisor stops our group, as for featured games.
    sleep(1);
    issue="NO RESPONSE FROM LAUNCHER";
}
static enum Result libraryMove(enum Page *page, enum Action action) {
    issue=NULL;
    if(action==BACK) *page=SHELF;
    else if(action==BROWSE) scan(filter);
    else if(action==LEFT || action==RIGHT) {
        int id=filter;
        do {
            id=(id+SYSTEMS+(action==RIGHT ? 1 : -1))%SYSTEMS;
            scan(id);
        } while(!total && id!=0);
    } else if(total && (action==UP || action==DOWN))
        selected=(selected+total+(action==DOWN ? 1 : -1))%total;
    else if(action==ACCEPT && total) {
        if(makeCommand(&games[selected],request)) return PLAY_LIBRARY;
        issue="RESCAN WITH X";
    }
    return STAY;
}
static void fill(int x,int y,int w,int h,unsigned rgb) {
    for(int j=y;j<y+h;++j) for(int i=x;i<x+w;++i) {
        unsigned char *p=pixels+(j*WIDTH+i)*3;
        *p++=rgb>>16; *p++=rgb>>8; *p=rgb;
    }
}
static void label(int x,int y,int end,const char *s,unsigned rgb) {
    int width=0;
    for(const unsigned char *u=(const unsigned char *)s;*u;u++)
        width+=advance[*u<32 || *u>126 ? '?' : *u];
    int start=x, span=end-x;
    if(width<span) width=span;
    if(width>span*3/2) width=span*3/2;
    while(*s) {
        unsigned c=(unsigned char)*s++;
        if(c<32 || c>126) c='?';
        if((x-start+advance[c])*span/width>span) return;
        for(int j=0;j<26;j++) for(int i=0;i<24;i++) {
            unsigned a=alpha[c][j*24+i];
            if(!a) continue;
            int at=start+(x+i-start)*span/width;
            if(at>=end) continue;
            unsigned char *p=pixels+((j+y)*WIDTH+at)*3;
            for(int k=0;k<3;k++)
                p[k]=(p[k]*(255-a)+((rgb>>(16-8*k))&255)*a)/255;
        }
        x+=advance[c];
    }
}
static void libraryDraw(void) {
    const unsigned mint=0x65e7ca, cream=0xfff4d7, gold=0xffca50, navy=0x0b1730;
    fill(0,0,640,480,navy);
    char counter[48];
    snprintf(counter,sizeof counter,"%d / %d",total ? selected+1 : 0,total);
    label(24,14,270,"GAME LIBRARY",gold);
    label(275,14,475,"<          >",mint);
    label(305,14,392,platforms[filter].label,cream);
    label(481,14,632,counter,mint);
    int first=selected>=ROWS ? selected-ROWS+1 : 0;
    for(int j=0;j<ROWS && first+j<total;j++) {
        int i=first+j,y=57+j*45;
        bool focus=i==selected;
        fill(20,y,600,41,focus ? 0x234967 : 0x142d4b);
        if(focus) fill(20,y,5,41,gold);
        label(35,y+7,111,platforms[games[i].system].label,mint);
        char title[256];
        strcpy(title,games[i].name);
        if(games[i].system!=NATIVE_DOOM) *strrchr(title,'.')=0;
        const char *name=title;
        if(!strncmp(title,"The Legend of Zelda - ",22)) name=title+14;
        if(!strcmp(title,"Pokemon - Yellow Version - Special Pikachu Edition"))
            name="Pokemon Yellow - Special Pikachu Edition";
        label(114,y+7,614,name,focus ? gold : cream);
    }
    if(!total) label(43,214,620,"NO GAMES FOUND   X TO RESCAN",cream);
    label(24,435,630,issue ? issue : "A PLAY    B HOME    X RESCAN    < > SYSTEM",issue ? gold : mint);
}
