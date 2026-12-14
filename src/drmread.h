#pragma once
#include <sys/ioctl.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <drm/drm.h>
static int probeFd=-1;
static unsigned crtc;
static int open_probe(void) {
  probeFd=open("/dev/dri/card1",O_RDONLY|O_CLOEXEC);
  if (probeFd<0) {perror("open display"); return 0;}
  uint32_t ids[8]={0};
  struct drm_mode_card_res res={.crtc_id_ptr=(uintptr_t)ids,.count_crtcs=8};
  if(ioctl(probeFd,DRM_IOCTL_MODE_GETRESOURCES,&res)<0){perror("read display");return 0;}
  for(int j=0;j<(int)res.count_crtcs && j<8;j++) {
    struct drm_mode_crtc m={.crtc_id=ids[j]};
    if(ioctl(probeFd,DRM_IOCTL_MODE_GETCRTC,&m)==0 && m.mode_valid) {
      crtc=ids[j];
      printf("Display %u, %ux%u, %u kHz, total %ux%u, %.5f Hz\n",crtc,m.mode.hdisplay,m.mode.vdisplay,m.mode.clock,m.mode.htotal,m.mode.vtotal,
        1000.*m.mode.clock/m.mode.htotal/m.mode.vtotal);
      return 1;
    }
  }
  return 0;
}
static struct drm_crtc_get_sequence sequence(void) {
  struct drm_crtc_get_sequence data={.crtc_id=crtc};
  if(ioctl(probeFd,DRM_IOCTL_CRTC_GET_SEQUENCE,&data)) perror("sequence");
  return data;
}
