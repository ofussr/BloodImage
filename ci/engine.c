#include "bloodimage.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

int main(int argc,char **argv) {
    assert(argc==2);
    const uint8_t *path=(void*)argv[1];
    size_t n=strlen(argv[1]);
    assert(!blood_thread_enter());
    assert(bv_version()==1);
    uint64_t m[8]={0};
    assert(!bv_decode(path,n,0,0,50,50,0,m,7));
    for(int i=0;i<12;i++) {
        uint64_t h=bv_decode(path,n,0,0,50,50,0,m,8);
        assert(h && m[4] && m[7]==m[0]*m[1]*4 && !m[5] && !m[6]);
        uint8_t *p=malloc(m[7]),dummy;
        assert(p && bv_pixels(h,p,m[7],&dummy,0));
        assert(!bv_pixels(h,p,m[7],&dummy,0));
        h=bv_anim(path,n);
        assert(h && bv_step(h,p,m[7],m[0],m[1]));
        assert(bv_release(h));
        assert(!bv_release(h));
        free(p);
    }
    blood_thread_leave();
    puts("ABI handles OK");
}
