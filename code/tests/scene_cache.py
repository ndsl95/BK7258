"""Exercise the actual slot selector against Scene21 tiers and pinned frames."""
from pathlib import Path
import subprocess
import tempfile

ap = Path("code/projects/wb5e_lvgl/ap")
source = (ap / "theme_engine/prefetch.inc").read_text()
selector = source[source.index("static unsigned replacement_slot("):source.index("static void tap_task(")]
test = r"""
#include <assert.h>
#include <stdio.h>
#include "themes/001-starry-night/manifest.h"
static unsigned tag[EXTRA],busy[EXTRA];
static unsigned slot_ptr(unsigned index){return index-ANCHORS;}
static int slot_busy(unsigned slot){return busy[slot];}
""" + selector + r"""
int main(void){
 unsigned want[]={0,1,2,3,4};
 for(unsigned l=0;l<4;l++){
  unsigned n=0;
  for(unsigned key=levels[l];key<levels[l+1];key++){
   if((key-levels[l])%step_for(l)==0)continue;
   assert(n<EXTRA);
   tag[n++]=key+1;
  }
  assert(n+8<=EXTRA);
  for(unsigned j=n;j<EXTRA;j++)tag[j]=0;
  assert(replacement_slot(0,l,want,5)==n);
 }
 // Upper tier fills 32 slots. Protect an imminent lower-tier frame,
 // a pinned frame, and both endpoint keys of the active tier.
 for(unsigned i=32;i<EXTRA;i++)tag[i]=i-30;
 tag[0]=levels[3]+1;
 tag[1]=levels[4];
 busy[36]=1;
 assert(replacement_slot(0,3,want,5)==37);
 tag[39]=0;
 assert(replacement_slot(0,3,want,5)==39);
 busy[37]=busy[38]=busy[39]=1;
 assert(replacement_slot(39,3,want,5)==EXTRA);
 puts("PASS Scene21 tier capacity, eviction protection and retry");
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "cache"
    subprocess.run(["cc","-std=c11","-O2","-Wall","-Werror","-I",str(ap),"-x","c","-","-o",str(exe)],
                   input=test,text=True,check=True)
    subprocess.run([exe],check=True)
