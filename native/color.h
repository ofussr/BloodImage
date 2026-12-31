// RGB and RGBA transforms. Keep samples at source precision up to the final conversion.
#include <lcms2.h>
#ifdef _WIN32
#include "windows/display.h"
#else
#include <xcb/xcb.h>
#include <pthread.h>
static pthread_once_t profile_once=PTHREAD_ONCE_INIT;
static cmsHPROFILE monitor;
#include <xcb/randr.h>
static int32_t display_x,display_y;
static int located;
static cmsHPROFILE output_profile(xcb_connection_t *c,xcb_window_t root,xcb_atom_t atom){
    if(!located)return NULL;
    const xcb_query_extension_reply_t *ext=xcb_get_extension_data(c,&xcb_randr_id);
    if(!ext||!ext->present)return NULL;
    xcb_randr_get_screen_resources_current_reply_t *sr=xcb_randr_get_screen_resources_current_reply(
        c,xcb_randr_get_screen_resources_current(c,root),NULL);
    if(!sr)return NULL;
    cmsHPROFILE selected=NULL;
    xcb_randr_crtc_t *crtcs=xcb_randr_get_screen_resources_current_crtcs(sr);
    for(int i=0;i<sr->num_crtcs&&!selected;i++){
        xcb_randr_get_crtc_info_reply_t *cr=xcb_randr_get_crtc_info_reply(c,
            xcb_randr_get_crtc_info(c,crtcs[i],sr->config_timestamp),NULL);
        if(!cr)continue;
        if(display_x>=cr->x&&display_x<cr->x+cr->width&&display_y>=cr->y&&display_y<cr->y+cr->height){
            xcb_randr_output_t *outputs=xcb_randr_get_crtc_info_outputs(cr);
            for(int j=0;j<cr->num_outputs&&!selected;j++){
                xcb_randr_get_output_property_reply_t *p=xcb_randr_get_output_property_reply(c,
                    xcb_randr_get_output_property(c,outputs[j],atom,XCB_GET_PROPERTY_TYPE_ANY,0,4194304,0,0),NULL);
                if(p&&p->format==8&&!p->bytes_after&&p->num_items){
                    selected=cmsOpenProfileFromMem(xcb_randr_get_output_property_data(p),p->num_items);
                    if(selected&&cmsGetColorSpace(selected)!=cmsSigRgbData){cmsCloseProfile(selected);selected=NULL;}
                }
                free(p);
            }
        }
        free(cr);
    }
    free(sr);
    return selected;
}
static void find_monitor(void){
    const char *path=getenv("BLOODVIEWER_ICC");
    if(path&&*path){
        monitor=cmsOpenProfileFromFile(path,"r");
    }else if(getenv("DISPLAY")){
        int screen=0;
        xcb_connection_t *c=xcb_connect(NULL,&screen);
        if(!xcb_connection_has_error(c)){
            xcb_screen_iterator_t it=xcb_setup_roots_iterator(xcb_get_setup(c));
            while(screen-->0&&it.rem)xcb_screen_next(&it);
            xcb_intern_atom_reply_t *a=xcb_intern_atom_reply(c,xcb_intern_atom(c,1,12,"_ICC_PROFILE"),NULL);
            if(it.rem&&a&&a->atom){
                monitor=output_profile(c,it.data->root,a->atom);
                xcb_get_property_reply_t *r=xcb_get_property_reply(c,xcb_get_property(c,0,it.data->root,
                    a->atom,XCB_GET_PROPERTY_TYPE_ANY,0,4194304),NULL);
                if(!monitor&&r&&r->format==8&&!r->bytes_after&&r->value_len)
                    monitor=cmsOpenProfileFromMem(xcb_get_property_value(r),r->value_len);
                free(r);
            }
            free(a);
        }
        xcb_disconnect(c);
    }
    if(monitor&&cmsGetColorSpace(monitor)!=cmsSigRgbData){cmsCloseProfile(monitor);monitor=NULL;}
    if(path&&*path&&!monitor)fprintf(stderr,"Invalid display ICC profile, using sRGB\n");
}
#endif
static int convert_rgb(Frame *f,const void *src,unsigned channels,unsigned bits,
                       const void *profile,size_t len){
    pthread_once(&profile_once,find_monitor);
    size_t n=(size_t)f->w*f->h;
    if(!monitor&&!len){
        if(src==f->data&&bits==8&&channels==4)return 1;
        for(size_t i=0;i<n;i++){
            for(unsigned c=0;c<channels;c++)
                f->data[4*i+c]=bits==8?((const byte*)src)[channels*i+c]:
                    (((const uint16_t*)src)[channels*i+c]+128)/257;
            if(channels==3)f->data[4*i+3]=255;
        }
        return 1;
    }
    cmsHPROFILE from=len&&len<=16777216?cmsOpenProfileFromMem(profile,len):NULL;
    if(len&&!from)return 0;
    if(!from)from=cmsCreate_sRGBProfile();
    cmsHPROFILE to=monitor?monitor:cmsCreate_sRGBProfile();
    unsigned input=channels==4?(bits==8?TYPE_RGBA_8:TYPE_RGBA_16):(bits==8?TYPE_RGB_8:TYPE_RGB_16);
    cmsHTRANSFORM t=from&&to?cmsCreateTransform(from,input,to,bits==16?TYPE_RGBA_16:TYPE_RGBA_8,INTENT_RELATIVE_COLORIMETRIC,
        cmsFLAGS_BLACKPOINTCOMPENSATION|(channels==4?cmsFLAGS_COPY_ALPHA:0)):NULL;
    if(t){
        if(bits==16){
            uint16_t row[4096];
            for(size_t i=0;i<n;i+=1024){
                size_t count=n-i<1024?n-i:1024;
                cmsDoTransform(t,(const uint16_t*)src+i*channels,row,count);
                for(size_t k=0;k<count;k++){
                    for(unsigned j=0;j<channels;j++)f->data[4*(i+k)+j]=(row[4*k+j]+128)/257;
                }
            }
        }else cmsDoTransform(t,src,f->data,n);
        if(channels==3)for(size_t i=0;i<n;i++)f->data[i*4+3]=255;
        cmsDeleteTransform(t);
    }
    if(from)cmsCloseProfile(from);
    if(to&&!monitor)cmsCloseProfile(to);
    return t!=NULL;
}
static void manage(Frame *f,const void *icc,size_t n){
    if(f->data&&!convert_rgb(f,f->data,4,8,icc,n))clear_frame(f);
}

// libpng has expanded gray and alpha to RGBA. Restore the native ICC input layout.
static int convert_gray(Frame *f,const byte *src,unsigned bits,const byte *profile,size_t len){
    pthread_once(&profile_once,find_monitor);
    if(!len||len>16777216)return 0;
    cmsHPROFILE from=cmsOpenProfileFromMem(profile,len);
    if(!from)return 0;
    cmsHPROFILE to=monitor?monitor:cmsCreate_sRGBProfile();
    cmsHTRANSFORM t=to&&cmsGetColorSpace(from)==cmsSigGrayData?
        cmsCreateTransform(from,TYPE_GRAY_16,to,TYPE_RGB_16,INTENT_RELATIVE_COLORIMETRIC,
                           cmsFLAGS_BLACKPOINTCOMPENSATION):NULL;
    cmsCloseProfile(from);
    if(!monitor&&to)cmsCloseProfile(to);
    if(!t)return 0;
    uint16_t gray[1024],rgb[3072];
    size_t n=(size_t)f->w*f->h;
    for(size_t i=0;i<n;i+=1024){
        size_t count=n-i<1024?n-i:1024;
        for(size_t k=0;k<count;k++){
            size_t p=4*(i+k);
            gray[k]=bits==16?((const uint16_t*)src)[p]:257*src[p];
        }
        cmsDoTransform(t,gray,rgb,count);
        for(size_t k=0;k<count;k++){
            size_t p=4*(i+k);
            f->data[p+3]=bits==16?(((const uint16_t*)src)[p+3]+128)/257:src[p+3];
            for(unsigned j=0;j<3;j++)f->data[p+j]=(rgb[3*k+j]+128)/257;
        }
    }
    cmsDeleteTransform(t);
    return 1;
}

// UI thread only, between joined decode jobs. Never replace a profile in use.
#ifndef _WIN32
int bv_monitor(int32_t x,int32_t y){
    const char *path=getenv("BLOODVIEWER_ICC");
    if((path&&*path)||!getenv("DISPLAY")||(located&&display_x==x&&display_y==y))return 0;
    int initial=!located;
    located=1;display_x=x;display_y=y;
    if(initial){pthread_once(&profile_once,find_monitor);return 0;}
    cmsHPROFILE old=monitor;
    monitor=NULL;
    find_monitor();
    int changed=old!=NULL||monitor!=NULL;
    if(old)cmsCloseProfile(old);
    return changed;
}
#endif
