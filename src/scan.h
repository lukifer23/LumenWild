#pragma once
// Optional phase reference for the GA36's half-rate setting. Native
// refresh always follows SDL's vsync. Never set a mode or submit a flip.
#if defined(__linux__) && __has_include(<drm/drm.h>)
#include <sys/ioctl.h>
#include <drm/drm.h>
#endif
static Uint64 align_half_scan(Uint64 deadline,Uint64 now,Uint64 scan,Uint64 freq) {
#ifdef DRM_IOCTL_CRTC_GET_SEQUENCE
  // This driver exposes one active panel on card1. Ask the kernel for
  // the last scan time on entry, then correct small timer drift every
  // few seconds. No persistent display handle, no waiting for vblank.
  int fd=open("/dev/dri/card1",O_RDONLY|O_CLOEXEC);
  if (fd<0) return deadline;
  uint32_t ids[4]={0};
  struct drm_mode_card_res res={.crtc_id_ptr=(uintptr_t)ids,.count_crtcs=4};
  if (!ioctl(fd,DRM_IOCTL_MODE_GETRESOURCES,&res)) {
    for (unsigned i=0;i<res.count_crtcs && i<4;i++) {
      struct drm_crtc_get_sequence ref={.crtc_id=ids[i]};
      if (ioctl(fd,DRM_IOCTL_CRTC_GET_SEQUENCE,&ref) || !ref.active || ref.sequence_ns<=0) continue;
      Uint64 last=(Uint64)(ref.sequence_ns*(freq/1.e9));
      // Ignore drivers using a different epoch from the SDL timer.
      if (last>now || now-last>scan*2) break;
      // Painting takes about 9-18 ms. Start 6 ms before the next scan
      // so submission falls safely inside the following scan interval.
      Uint64 candidate=last+scan-freq*6/1000;
      while (candidate+scan/2<deadline) candidate+=scan;
      deadline=candidate;
      break;
    }
  }
  close(fd);
#else
  (void)now; (void)scan; (void)freq;
#endif
  return deadline;
}
