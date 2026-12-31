// Native codec adapter. Decoder handles stay local to one call.
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <time.h>
#include <jpeglib.h>
#include <png.h>
#include <tiffio.h>
#include <libheif/heif.h>
#include <gif_lib.h>
#include <libexif/exif-data.h>

typedef unsigned char byte;
#ifdef _WIN32
#include "windows/files.h"
#else
#define bv_input(p) fopen(p,"rb")
#define bv_gif_input(p) DGifOpenFileName(p,NULL)
#define bv_gif_finish(g) DGifCloseFile(g,NULL)
#endif
typedef struct { unsigned w,h; byte *data; } Frame;
static int valid(unsigned w,unsigned h){
    return w && h && w<=16384 && h<=16384 && (uint64_t)w*h<=75000000;
}
static int alloc_frame(Frame *f,unsigned w,unsigned h){
    if(!valid(w,h))return 0;
    f->w=w; f->h=h; f->data=malloc((size_t)w*h*4);
    return f->data!=NULL;
}
static void clear_frame(Frame *f){ free(f->data); f->data=NULL; }
#include "color.h"
static void orient(Frame *f,unsigned o){
    if(o<2 || o>8 || !f->data)return;
    unsigned w=f->w,h=f->h;
    Frame dst={0};
    if(!alloc_frame(&dst,o>=5?h:w,o>=5?w:h)){clear_frame(f);return;}
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
        unsigned u=o>=5?y:x,v=o>=5?x:y;
        if(o==2||o==3||o==6||o==7)u=dst.w-1-u;
        if(o==3||o==4||o==7||o==8)v=dst.h-1-v;
        memcpy(dst.data+4*(v*dst.w+u),f->data+4*(y*w+x),4);
    }
    clear_frame(f); *f=dst;
}
typedef struct { struct jpeg_error_mgr err; jmp_buf jump; } JError;
static void jpgfail(j_common_ptr c){longjmp(((JError*)c->err)->jump,1);}
static void jpeg_read_frame(FILE *in,Frame *f){
    struct jpeg_decompress_struct *j=calloc(1,sizeof(*j));
    if(!j)return;
    JError err;
    j->err=jpeg_std_error(&err.err); err.err.error_exit=jpgfail;
    if(setjmp(err.jump)){clear_frame(f);goto done;}
    jpeg_create_decompress(j);
    jpeg_stdio_src(j,in);
    jpeg_save_markers(j,JPEG_APP0+1,65535);
    jpeg_save_markers(j,JPEG_APP0+2,65535);
    jpeg_read_header(j,TRUE);
    if(!alloc_frame(f,j->image_width,j->image_height))goto done;
    j->out_color_space=JCS_EXT_RGBA;
    jpeg_start_decompress(j);
    while(j->output_scanline<j->output_height){
        JSAMPROW row=f->data+j->output_scanline*f->w*4;
        jpeg_read_scanlines(j,&row,1);
    }
    byte *icc=NULL; unsigned len=0;
    jpeg_read_icc_profile(j,&icc,&len);
    manage(f,icc,len);free(icc);
    for(jpeg_saved_marker_ptr m=j->marker_list;m;m=m->next){
        if(m->marker!=JPEG_APP0+1||m->data_length<6||memcmp(m->data,"Exif\0\0",6))continue;
        ExifData *ex=exif_data_new_from_data(m->data,m->data_length);
        if(!ex)continue;
        ExifEntry *o=exif_content_get_entry(ex->ifd[EXIF_IFD_0],EXIF_TAG_ORIENTATION);
        if(o&&o->data&&o->size>=2)orient(f,exif_get_short(o->data,exif_data_get_byte_order(ex)));
        exif_data_unref(ex);break;
    }
    jpeg_finish_decompress(j);
done:
    jpeg_destroy_decompress(j);free(j);
}
#include "raster.h"
static void read_heic(const char *path,Frame *f){
    struct heif_context *c=heif_context_alloc();
    struct heif_image_handle *handle=NULL;
    struct heif_image *im=NULL;
    if(!c)return;
    heif_context_set_max_decoding_threads(c,2);
    if(heif_context_read_from_file(c,path,NULL).code ||
       heif_context_get_primary_image_handle(c,&handle).code ||
       !valid(heif_image_handle_get_width(handle),heif_image_handle_get_height(handle)) ||
       heif_decode_image(handle,&im,heif_colorspace_RGB,heif_chroma_interleaved_RGBA,NULL).code)goto done;
    int stride=0;
    const byte *src=heif_image_get_plane_readonly(im,heif_channel_interleaved,&stride);
    int width=heif_image_get_primary_width(im),height=heif_image_get_primary_height(im);
    if(src&&valid(width,height)&&stride>=4*width&&alloc_frame(f,width,height)){
        for(unsigned y=0;y<f->h;y++)memcpy(f->data+y*f->w*4,src+(size_t)y*stride,f->w*4);
        size_t size=heif_image_handle_get_raw_color_profile_size(handle);
        byte *icc=size&&size<=16777216?malloc(size):NULL;
        if(size&&(!icc||heif_image_handle_get_raw_color_profile(handle,icc).code))clear_frame(f);
        else if(size)manage(f,icc,size);
        else manage(f,NULL,0);
        free(icc);
    }
done:
    if(im)heif_image_release(im);
    if(handle)heif_image_handle_release(handle);
    heif_context_free(c);
}
static uint32_t get32(byte *p){uint32_t v; memcpy(&v,p,4);return v;}
static void bc1_color(uint16_t v,byte *p){
    p[0]=(v>>11)*255/31; p[1]=((v>>5)&63)*255/63; p[2]=(v&31)*255/31;p[3]=255;
}
static void read_dds(FILE *in,Frame *f){
    byte header[128],b[8];
    if(fread(header,1,128,in)!=128||memcmp(header,"DDS ",4)||memcmp(header+84,"DXT1",4)
       ||!alloc_frame(f,get32(header+16),get32(header+12)))return;
    for(unsigned y=0;y<f->h;y+=4)for(unsigned x=0;x<f->w;x+=4){
        if(fread(b,1,8,in)!=8){clear_frame(f);return;}
        unsigned a=b[0]+256*b[1],d=b[2]+256*b[3];
        byte colors[4][4]={{0}};
        bc1_color(a,colors[0]);bc1_color(d,colors[1]);
        for(int i=0;i<4;i++){
            int u=colors[0][i],v=colors[1][i];
            colors[2][i]=a>d?(2*u+v)/3:(u+v)/2;
            colors[3][i]=a>d?(u+2*v)/3:0;
        }
        for(unsigned j=0;j<4&&y+j<f->h;j++)for(unsigned i=0;i<4&&x+i<f->w;i++)
            memcpy(f->data+4*((y+j)*f->w+x+i),colors[(b[4+j]>>(2*i))&3],4);
    }
}
// GIF implementation
#include <libraw/libraw.h>
static int camera_path(const char *name){
    const char *ext=strrchr(name,'.');
    if(!ext)return 0;
    const char *types[]={".dng",".cr2",".cr3",".arw",".nef",".rw2",".raf",".orf",".pef",".raw",NULL};
    for(int i=0;types[i];i++)if(!strcasecmp(ext,types[i]))return 1;
    return 0;
}
static void develop(const char *path,Frame *f,int mode){
    libraw_data_t *r=libraw_init(0);
    if(!r)return;
    #ifdef _WIN32
    wchar_t file[32768];
    int err=wide_path(path,file)?libraw_open_wfile(r,file):LIBRAW_IO_ERROR;
#else
    int err=libraw_open_file(r,path);
#endif
    if(err||!valid(r->sizes.raw_width,r->sizes.raw_height))goto done;
    r->params.use_camera_wb=(mode&4)==0;
    r->params.use_auto_wb=(mode&4)!=0;
    if(mode&8){
        if(r->idata.filters<=1000 || r->idata.colors!=3)goto done;
        r->params.user_qual=0; // Bilinear diagnostic for standard Bayer data only.
    }
    r->params.output_color=1;
    r->params.output_bps=16;
    r->params.half_size=0;
    r->params.gamm[0]=1.0/2.4;
    r->params.gamm[1]=12.92;
    if((err=libraw_unpack(r))||(err=libraw_dcraw_process(r)))goto done;
    libraw_processed_image_t *p=libraw_dcraw_make_mem_image(r,&err);
    // The exported image owns its storage. Drop unpacked sensor buffers before RGBA allocation.
    libraw_close(r); r=NULL;
    if(!p)goto done;
    if(p->type==LIBRAW_IMAGE_BITMAP&&p->bits==16&&p->colors==3&&
       (uint64_t)p->width*p->height*6<=p->data_size&&alloc_frame(f,p->width,p->height)){
        if(!convert_rgb(f,p->data,3,16,NULL,0))clear_frame(f);
    }
    libraw_dcraw_clear_mem(p);
done:
    if(err)fprintf(stderr,"LibRaw: %s\n",libraw_strerror(err));
    if(r)libraw_close(r);
}
// Incremental GIF compositor. Only the canvas, restore buffer and one row persist.
typedef struct {
    GifFileType *g;
    char *path;
    Frame canvas;
    byte *saved,*row;
    int loops, repetitions, frames;
    GifImageDesc previous;
    GraphicsControlBlock last;
} Animation;

void bv_gif_close(uint64_t id){
    Animation *a=(Animation*)(uintptr_t)id;
    if(!a)return;
    if(a->g)bv_gif_finish(a->g);
    clear_frame(&a->canvas);
    free(a->saved);free(a->row);free(a->path);free(a);
}
uint64_t bv_gif_open(const byte *name,size_t n){
    Animation *a=calloc(1,sizeof(*a));
    if(!a)return 0;
    a->path=strndup((const char*)name,n);
    a->loops=-1;
    if(a->path)a->g=bv_gif_input(a->path);
    if(!a->g||!alloc_frame(&a->canvas,a->g->SWidth,a->g->SHeight)
       ||!(a->row=malloc(a->canvas.w))){
        bv_gif_close((uintptr_t)a);return 0;
    }
    memset(a->canvas.data,0,4*a->canvas.w*a->canvas.h);
    return (uintptr_t)a;
}
static void dispose(Animation *a){
    Frame *f=&a->canvas;
    GifImageDesc p=a->previous;
    if(a->last.DisposalMode==DISPOSE_PREVIOUS&&a->saved)
        memcpy(f->data,a->saved,4*f->w*f->h);
    if(a->last.DisposalMode==DISPOSE_BACKGROUND){
        byte bg[4]={0};
        ColorMapObject *map=a->g->SColorMap;
        if(a->last.TransparentColor<0&&map&&a->g->SBackGroundColor<map->ColorCount){
            memcpy(bg,&map->Colors[a->g->SBackGroundColor],3);bg[3]=255;
        }
        for(int y=p.Top;y<p.Top+p.Height;y++)for(int x=p.Left;x<p.Left+p.Width;x++)
            memcpy(f->data+4*(y*f->w+x),bg,4);
    }
}
static int advance(Animation *a){
    GraphicsControlBlock ctl={.TransparentColor=-1};
    Frame *f=&a->canvas;
    size_t len=4*f->w*f->h;
    for(;;){
        GifFileType *g=a->g;
        GifRecordType kind;
        if(!g||DGifGetRecordType(g,&kind)!=GIF_OK)return 0;
        if(kind==TERMINATE_RECORD_TYPE){
            if(!a->frames||a->loops<0||(a->loops>0&&a->repetitions>=a->loops))return 0;
            bv_gif_finish(g);
            a->g=bv_gif_input(a->path);
            if(!a->g||a->g->SWidth!=f->w||a->g->SHeight!=f->h)return 0;
            memset(f->data,0,len);a->frames=0;a->repetitions++;
            a->last.DisposalMode=0;
            continue;
        }
        if(kind==EXTENSION_RECORD_TYPE){
            int type;byte *b=NULL;
            if(DGifGetExtension(g,&type,&b)!=GIF_OK)return 0;
            int loop=b&&type==APPLICATION_EXT_FUNC_CODE&&b[0]==11&&
                (!memcmp(b+1,"NETSCAPE2.0",11)||!memcmp(b+1,"ANIMEXTS1.0",11));
            if(b&&type==GRAPHICS_EXT_FUNC_CODE&&b[0]==4)DGifExtensionToGCB(b[0],b+1,&ctl);
            while(b){
                if(DGifGetExtensionNext(g,&b)!=GIF_OK)return 0;
                if(loop&&b&&b[0]==3&&b[1]==1)a->loops=b[2]+256*b[3];
            }
            continue;
        }
        if(kind!=IMAGE_DESC_RECORD_TYPE||DGifGetImageDesc(g)!=GIF_OK)return 0;
        GifImageDesc d=g->Image;
        ColorMapObject *map=d.ColorMap?d.ColorMap:g->SColorMap;
        if(!map||!d.Width||!d.Height||d.Left+d.Width>f->w||d.Top+d.Height>f->h)return 0;
        dispose(a);
        if(ctl.DisposalMode==DISPOSE_PREVIOUS){
            if(!a->saved)a->saved=malloc(len);
            if(!a->saved)return 0;
            memcpy(a->saved,f->data,len);
        }
        int starts[]={0,4,2,1},steps[]={8,8,4,2};
        for(int pass=0;pass<(d.Interlace?4:1);pass++)
        for(int y=starts[pass];y<d.Height;y+=d.Interlace?steps[pass]:1){
            if(DGifGetLine(g,a->row,d.Width)!=GIF_OK)return 0;
            for(int x=0;x<d.Width;x++){
                int i=a->row[x];
                if(i==ctl.TransparentColor)continue;
                if(i>=map->ColorCount)return 0;
                byte *p=f->data+4*((d.Top+y)*f->w+x+d.Left);
                memcpy(p,&map->Colors[i],3);p[3]=255;
            }
        }
        a->previous=d;a->last=ctl;a->frames++;
        return ctl.DelayTime?ctl.DelayTime*10:100;
    }
}
uint64_t bv_gif_next(uint64_t id,byte *dst,size_t n){
    Animation *a=(Animation*)(uintptr_t)id;
    if(!a||n!=a->canvas.w*a->canvas.h*4)return 0;
    int delay=advance(a);
    if(delay){Frame out={a->canvas.w,a->canvas.h,dst};if(!convert_rgb(&out,a->canvas.data,4,8,NULL,0))return 0;}
    return delay;
}
static void read_gif(const char *path,Frame *f){
    uint64_t id=bv_gif_open((const byte*)path,strlen(path));
    Animation *a=(Animation*)(uintptr_t)id;
    if(a&&advance(a)){*f=a->canvas;a->canvas.data=NULL;}
    bv_gif_close(id);
}
uint64_t bv_open_mode(const byte *name,size_t n,int rotation,int mode,uint64_t *w,uint64_t *h){
    char *path=strndup((const char*)name,n);
    if(!path)return 0;
    Frame *f=calloc(1,sizeof(Frame));
    FILE *in=bv_input(path);
    byte b[12];
    if(f&&in&&fread(b,1,12,in)==12){
        rewind(in);
        if(camera_path(path))develop(path,f,mode);
        else if(b[0]==255&&b[1]==216)jpeg_read_frame(in,f);
        else if(!png_sig_cmp(b,0,8))read_png(in,f);
        else if(!memcmp(b,"DDS ",4)){read_dds(in,f);manage(f,NULL,0);}
        else if(!memcmp(b,"GIF8",4)){read_gif(path,f);manage(f,NULL,0);}
        else if(!memcmp(b+4,"ftyp",4))read_heic(path,f);
        else if(!memcmp(b,"II",2)||!memcmp(b,"MM",2))read_tif(path,f);
        orient(f,(int[]){1,6,3,8}[rotation&3]);
    }
    if(in)fclose(in);
    free(path);
    if(!f||!f->data){free(f);return 0;}
    *w=f->w;*h=f->h;return (uintptr_t)f;
}
void bv_take(uint64_t token,byte *p,size_t n){
    Frame *f=(Frame*)(uintptr_t)token;
    if(f&&n==4*f->w*f->h)memcpy(p,f->data,n);
    if(f){clear_frame(f);free(f);}
}

// Blood owns the pixels. No decoder may free or resize a borrowed buffer.
int bv_display(const byte *src,size_t n,byte *pixels,size_t len,uint64_t w,uint64_t h){
    if(w>16384||h>16384||!valid(w,h)||len!=w*h*4)return 0;
    Frame f={w,h,pixels};
    if(n>=2&&src[0]==255&&src[1]==216){
        struct jpeg_decompress_struct *j=calloc(1,sizeof(*j));
        if(!j)return 0;
        JError err;
        j->err=jpeg_std_error(&err.err);j->err->error_exit=jpgfail;
        if(setjmp(err.jump)){jpeg_destroy_decompress(j);free(j);return 0;}
        jpeg_create_decompress(j);
        jpeg_mem_src(j,src,n);
        jpeg_save_markers(j,JPEG_APP0+1,65535);
        jpeg_save_markers(j,JPEG_APP0+2,65535);
        jpeg_read_header(j,TRUE);
        if(j->image_width!=w||j->image_height!=h||j->num_components!=3){
            jpeg_destroy_decompress(j);free(j);return 0;
        }
        byte *icc=NULL; unsigned size=0;
        jpeg_read_icc_profile(j,&icc,&size);
        jpeg_destroy_decompress(j);free(j);
        int ok=convert_rgb(&f,pixels,4,8,icc,size);
        free(icc);return ok;
    }
    return convert_rgb(&f,pixels,4,8,NULL,0);
}

// Little CMS is the reference until BloodColor has equivalent profile support.
int bv_wide(const uint16_t *samples,size_t count,byte *pixels,size_t len,uint64_t w,uint64_t h,
            uint64_t channels,const byte *icc,size_t icc_len){
    if(w>16384||h>16384||!valid(w,h)||len!=4*w*h||(channels!=3&&channels!=4)||count!=w*h*channels)return 0;
    Frame f={w,h,pixels};
    return convert_rgb(&f,samples,channels,16,icc,icc_len);
}
int bv_tagged(byte *pixels,size_t len,uint64_t w,uint64_t h,const byte *icc,size_t icc_len){
    if(w>16384||h>16384||!valid(w,h)||len!=4*w*h)return 0;
    Frame f={w,h,pixels};
    return convert_rgb(&f,pixels,4,8,icc,icc_len);
}

// Retain the original entry point for the decoder benchmark.
uint64_t bv_open(const byte *name,size_t n,int rotation,uint64_t *w,uint64_t *h){
    return bv_open_mode(name,n,rotation,0,w,h);
}

// Inspect the primary item while the caller retains the encoded buffer.
int bv_heic_info(const byte *data,size_t n,uint64_t *values,size_t count){
    if(count!=9||n<12)return 0;
    struct heif_context *c=heif_context_alloc();
    struct heif_image_handle *h=NULL;
    struct heif_color_profile_nclx *nc=NULL;
    if(!c)return 0;
    int ok=0;
    if(heif_context_read_from_memory_without_copy(c,data,n,NULL).code||
       heif_context_get_primary_image_handle(c,&h).code)goto finish;
    int w=heif_image_handle_get_width(h),height=heif_image_handle_get_height(h);
    if(!valid(w,height))goto finish;
    int depth=heif_image_handle_get_luma_bits_per_pixel(h);
    values[0]=w;values[1]=height;values[2]=depth>0?depth:0;
    values[3]=heif_image_handle_has_alpha_channel(h)!=0;
    values[4]=heif_image_handle_get_raw_color_profile_size(h);
    if(!heif_image_handle_get_nclx_color_profile(h,&nc).code&&nc){
        values[5]=nc->color_primaries;
        values[6]=nc->transfer_characteristics;
        values[7]=nc->matrix_coefficients;
        values[8]=nc->full_range_flag?1:0;
    }
    ok=1;
finish:
    if(nc)heif_nclx_color_profile_free(nc);
    if(h)heif_image_handle_release(h);
    heif_context_free(c);
    return ok;
}

uint64_t bv_available(void){
#ifdef _WIN32
    MEMORYSTATUSEX m={.dwLength=sizeof m};
    return GlobalMemoryStatusEx(&m)?m.ullAvailPhys:0;
#else
    FILE *file=fopen("/proc/meminfo","r");
    if(!file)return 0;
    char line[256];
    unsigned long long kb=0;
    while(fgets(line,sizeof line,file))
        if(sscanf(line,"MemAvailable: %llu kB",&kb)==1)break;
    fclose(file);
    return kb*1024;
#endif
}
