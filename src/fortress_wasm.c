#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "finders.h"

#define OUT_CAP (8 * 1024 * 1024)
static char out[OUT_CAP];
static int out_len = 0;

const char *piece_name(int t) {
  static const char *names[] = {
    "Start", "Bridge straight", "Bridge crossing", "Fortified crossing",
    "Bridge stairs", "Blaze spawner bridge", "Bridge corridor entrance",
    "Corridor straight", "Corridor crossing", "Corridor right turn",
    "Corridor left turn", "Corridor stairs", "Corridor T-crossing",
    "Nether wart corridor", "End"
  };
  return (t >= 0 && t < PIECE_COUNT) ? names[t] : "Unknown";
}
int getResultPtr(void) { return (int)(uintptr_t)out; }
int getResultLen(void) { return out_len; }
unsigned int getResultByte(int index) {
  if (index < 0 || index >= out_len) return 0;
  return (unsigned char)out[index];
}

int scanFortresses(uint32_t seedLo, uint32_t seedHi, int radiusBlocks) {
  uint64_t seed = ((uint64_t)seedHi << 32) | (uint64_t)seedLo;
  Generator g;
  StructureConfig cfg;
  Piece pieces[512];
  int count = 0;
  out_len = 0;
  if (radiusBlocks < 1000) radiusBlocks = 1000;
  if (radiusBlocks > 2000000) radiusBlocks = 2000000;
  setupGenerator(&g, MC_1_21_WD, 0);
  applySeed(&g, -1, seed);
  if (!getStructureConfig(Fortress, MC_1_21_WD, &cfg)) return 0;
  int regionBlocks = cfg.regionSize * 16;
  int rr = radiusBlocks / regionBlocks + 2;
  int written = snprintf(out, OUT_CAP, "{\"seed\":\"%llu\",\"radius\":%d,\"fortresses\":[",
                         (unsigned long long)seed, radiusBlocks);
  out_len = written;
  int first = 1;
  for (int rz = -rr; rz <= rr; rz++) {
    for (int rx = -rr; rx <= rr; rx++) {
      Pos p;
      if (!getStructurePos(Fortress, MC_1_21_WD, seed, rx, rz, &p)) continue;
      long long d2 = (long long)p.x*p.x + (long long)p.z*p.z;
      if (d2 > (long long)radiusBlocks*radiusBlocks) continue;
      if (!isViableStructurePos(Fortress, &g, p.x, p.z, 0)) continue;
      int n = getFortressPieces(pieces, 512, MC_1_21_WD, seed, p.x >> 4, p.z >> 4);
      if (n <= 0) continue;
      int bridges=0, corridors=0, crossings=0, spawners=0, wart=0;
      int minx=2147483647,minz=2147483647,maxx=-2147483647,maxz=-2147483647;
      for (int i=0; i<n && i<512; i++) {
        int t=pieces[i].type;
        if (t>=BRIDGE_STRAIGHT && t<=BRIDGE_CORRIDOR_ENTRANCE) bridges++;
        if (t>=CORRIDOR_STRAIGHT && t<=CORRIDOR_NETHER_WART) corridors++;
        if (t==BRIDGE_CROSSING || t==BRIDGE_FORTIFIED_CROSSING || t==CORRIDOR_CROSSING || t==CORRIDOR_T_CROSSING) crossings++;
        if (t==BRIDGE_SPAWNER) spawners++;
        if (t==CORRIDOR_NETHER_WART) wart++;
        if (pieces[i].bb0.x < minx) minx=pieces[i].bb0.x;
        if (pieces[i].bb0.z < minz) minz=pieces[i].bb0.z;
        if (pieces[i].bb1.x > maxx) maxx=pieces[i].bb1.x;
        if (pieces[i].bb1.z > maxz) maxz=pieces[i].bb1.z;
      }
      // Transparent layout heuristic; not a spawn-rate or block-level simulation.
      double score = corridors*1.0 + bridges*0.65 + crossings*2.5 + spawners*1.5 + wart*0.4;
      if (!first) written=snprintf(out+out_len, OUT_CAP-out_len, ",");
      else written=0;
      out_len += written; first=0;
      written=snprintf(out+out_len, OUT_CAP-out_len,
        "{\"x\":%d,\"z\":%d,\"pieces\":%d,\"bridges\":%d,\"corridors\":%d,\"crossings\":%d,\"spawners\":%d,\"wart\":%d,\"width\":%d,\"depth\":%d,\"score\":%.2f,\"layout\":[",
        p.x,p.z,n,bridges,corridors,crossings,spawners,wart,maxx-minx+1,maxz-minz+1,score);
      out_len += written;
      for (int i=0; i<n && i<512; i++) {
        written=snprintf(out+out_len, OUT_CAP-out_len,
          "%s{\"type\":\"%s\",\"x\":%d,\"y\":%d,\"z\":%d,\"x0\":%d,\"z0\":%d,\"x1\":%d,\"z1\":%d,\"rotation\":%d}",
          i ? "," : "", piece_name(pieces[i].type), pieces[i].pos.x,pieces[i].pos.y,pieces[i].pos.z,
          pieces[i].bb0.x,pieces[i].bb0.z,pieces[i].bb1.x,pieces[i].bb1.z,pieces[i].rot);
        if (written < 0 || written >= OUT_CAP-out_len) break;
        out_len += written;
      }
      written=snprintf(out+out_len, OUT_CAP-out_len, "]}");
      if (written < 0 || written >= OUT_CAP-out_len) break;
      out_len += written;
      if (out_len > OUT_CAP-20000) goto finish;
    }
  }
finish:
  written=snprintf(out+out_len, OUT_CAP-out_len, "]}");
  out_len += written;
  return out_len;
}
