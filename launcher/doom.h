// Native integration for the Chocolate Doom already on goodluckOS.
// Nothing from the console's OS or game data is bundled in our release.
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>

#define DOOM_ENGINE "/usr/bin/chocolate-doom"
#define DOOM_DATA "/usr/share/games/doom/doom1.wad"
#define DOOM_BASE "/home/player/.local/tekko-doom"
#define DOOM_LAUNCH "/home/player/lumenwild-v2/home --doom"

static const char *const doomCommands[]={
    DOOM_LAUNCH, "/home/player/lumenwild-v2/home --freedoom1", "/home/player/lumenwild-v2/home --freedoom2",
    "/home/player/lumenwild-v2/home --freedm"
};
struct DoomGame { char path[1024]; int episodes; };

static uint32_t wad32(const unsigned char *p) {
    return p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}

// Check the directory, every lump's bounds and the complete campaign map sets.
// Freedoom phases also require the FREEDOOM signature and matching map format.
static int doomEpisodes(const char *path,int phase) {
    struct stat st;
    if(lstat(path,&st) || !S_ISREG(st.st_mode) || st.st_size<12) return 0;
    FILE *f=fopen(path,"rb");
    if(!f) return 0;
    unsigned char entry[16];
    unsigned maps[4]={0};
    uint32_t sequel=0;
    bool freedoom=false, deathmatch=false;
    int result=0;
    if(fread(entry,1,12,f)!=12 || memcmp(entry,"IWAD",4)) goto out;
    uint32_t n=wad32(entry+4), at=wad32(entry+8);
    if(n>65536 || at<12 || at+(uint64_t)n*16>(uint64_t)st.st_size ||
       fseek(f,(long)at,SEEK_SET)) goto out;
    for(uint32_t i=0;i<n;i++) {
        if(fread(entry,1,16,f)!=16 ||
           (uint64_t)wad32(entry)+wad32(entry+4)>(uint64_t)st.st_size) goto out;
        const unsigned char *s=entry+8;
        if(!memcmp(s,"FREEDOOM",8)) freedoom=true;
        if(!memcmp(s,"FREEDM\0",7)) deathmatch=true;
        if(!memcmp(s,"MAP",3) && s[3]>='0' && s[3]<='3' &&
           s[4]>='0' && s[4]<='9' && !s[5]) {
            unsigned map=10*(s[3]-'0')+s[4]-'0';
            if(map && map<=32) sequel|=1u<<(map-1);
        }
        if(s[0]=='E' && s[1]>='1' && s[1]<='4' && s[2]=='M' &&
           s[3]>='1' && s[3]<='9' && !s[4])
            maps[s[1]-'1'] |= 1u<<(s[3]-'1');
    }
    if(freedoom!=(phase!=0) || deathmatch!=(phase==3)) goto out;
    if(phase>=2) {
        if(sequel==UINT32_MAX) result=1;
        goto out;
    }
    if(maps[0]==511) {
        if(!maps[1] && !maps[2] && !maps[3]) result=1;
        if(maps[1]==511 && maps[2]==511 && (!maps[3] || maps[3]==511))
            result=maps[3] ? 4 : 3;
    }
    if(phase==1 && result!=4) result=0;
out:
    fclose(f);
    return result;
}

static struct DoomGame findDoom(int phase) {
    struct DoomGame best={{0},0};
    if(access(DOOM_ENGINE,X_OK)) return best;
    char dir[820];
    if(snprintf(dir,sizeof dir,"%s/doom",romRoot)>=(int)sizeof dir) return best;
    if(phase) {
        snprintf(best.path,sizeof best.path,"%s/%s",dir,phase==3 ? "freedm.wad" :
                 phase==2 ? "freedoom2.wad" : "freedoom1.wad");
        best.episodes=doomEpisodes(best.path,phase);
        return best;
    }
    DIR *stream=opendir(dir);
    if(stream) {
        struct dirent *item;
        while((item=readdir(stream))) {
            const char *name=item->d_name;
            if(strcasecmp(name,"doom.wad") && strcasecmp(name,"doomu.wad") &&
               strcasecmp(name,"doom1.wad")) continue;
            char path[1024];
            if(snprintf(path,sizeof path,"%s/%s",dir,name)>=(int)sizeof path) continue;
            int e=doomEpisodes(path,0);
            if(e>best.episodes || (e && e==best.episodes && strcmp(path,best.path)<0)) {
                strcpy(best.path,path);
                best.episodes=e;
            }
        }
        closedir(stream);
    }
    if(!best.episodes) {
        strcpy(best.path,DOOM_DATA);
        best.episodes=doomEpisodes(best.path,0);
    }
    return best;
}

static bool doomDir(const char *path) {
    struct stat st;
    if(mkdir(path,0700) && errno!=EEXIST) return false;
    return !lstat(path,&st) && S_ISDIR(st.st_mode);
}

static bool doomDefaults(const char *path,const char *data) {
    int fd=open(path,O_WRONLY|O_CREAT|O_EXCL,0600);
    if(fd<0) return errno==EEXIST && regular(path);
    size_t n=strlen(data);
    bool ok=write(fd,data,n)==(ssize_t)n && fsync(fd)==0;
    if(close(fd)) ok=false;
    if(!ok) unlink(path);
    return ok;
}

static int runDoom(int phase,const char *demo) {
    struct DoomGame g=findDoom(phase);
    if(!g.episodes) { fputs("Doom engine or IWAD unavailable\n",stderr); return 1; }
    const char *profile=phase==3 ? DOOM_BASE "/freedm" :
                        phase==1 ? DOOM_BASE "/freedoom1" :
                        phase==2 ? DOOM_BASE "/freedoom2" :
                        g.episodes==1 ? DOOM_BASE "/shareware" :
                        g.episodes==4 ? DOOM_BASE "/ultimate" : DOOM_BASE "/registered";
    if(!doomDir("/home/player/.local") || !doomDir(DOOM_BASE) || !doomDir(profile) ||
       chdir(profile) || !doomDir("saves") || setenv("XDG_DATA_HOME",profile,1) ||
       !doomDefaults("default.cfg",
          "use_mouse 0\nuse_joystick 1\njoyb_fire 7\njoyb_use 1\njoyb_speed 2\n"
          "joyb_strafe -1\nscreenblocks 10\nsnd_musicdevice 3\nsnd_sfxdevice 3\n") ||
       !doomDefaults("chocolate-doom.cfg",
          "fullscreen 1\nfullscreen_width 640\nfullscreen_height 480\n"
          "aspect_ratio_correct 1\nsmooth_pixel_scaling 0\nshow_endoom 0\n"
          "startup_delay 0\nvanilla_savegame_limit 0\n"
          "joystick_guid \"1900c621474133362d4d422047616d00\"\njoystick_index 0\n"
          "use_analog 1\njoystick_x_axis 2\njoystick_y_axis 1\njoystick_strafe_axis 0\n"
          "joystick_turn_sensitivity 25\njoystick_move_sensitivity 25\n"
          "joystick_x_dead_zone 25\njoystick_y_dead_zone 25\njoystick_strafe_dead_zone 25\n"
          "joyb_fire 7\njoyb_use 1\njoyb_speed 2\njoyb_strafe -1\n"
          "joyb_menu_activate 9\njoyb_toggle_automap 8\njoyb_prevweapon 4\njoyb_nextweapon 5\n")) {
        perror("Doom profile");
        return 1;
    }
    char *args[]={DOOM_ENGINE,"-iwad",g.path,"-config","default.cfg",
        "-extraconfig","chocolate-doom.cfg","-savedir","saves",
        demo ? "-timedemo" : NULL,(char *)demo,NULL};
    execv(DOOM_ENGINE,args);
    perror(DOOM_ENGINE);
    return 1;
}
