static void read_png(FILE *in,Frame *f){
    png_structp p=png_create_read_struct(PNG_LIBPNG_VER_STRING,NULL,NULL,NULL);
    if(!p)return;
    png_infop info=png_create_info_struct(p);
    byte *volatile pixels=NULL;
    if(!info||setjmp(png_jmpbuf(p))){clear_frame(f);goto done;}
    png_init_io(p,in);
    png_set_user_limits(p,16384,16384);
    png_read_info(p,info);
    if(!alloc_frame(f,png_get_image_width(p,info),png_get_image_height(p,info)))goto done;
    unsigned depth=png_get_bit_depth(p,info),color=png_get_color_type(p,info);
    if(color==PNG_COLOR_TYPE_PALETTE)png_set_palette_to_rgb(p);
    if(depth<8)png_set_expand_gray_1_2_4_to_8(p);
    if(!(color&PNG_COLOR_MASK_COLOR))png_set_gray_to_rgb(p);
    if(png_get_valid(p,info,PNG_INFO_tRNS))png_set_tRNS_to_alpha(p);
    else if(!(color&PNG_COLOR_MASK_ALPHA))png_set_add_alpha(p,65535,PNG_FILLER_AFTER);
    if(depth==16)png_set_swap(p); // Linux amd64
    int passes=png_set_interlace_handling(p);
    png_read_update_info(p,info);
    unsigned stride=4*f->w*(depth==16?2:1);
    if(png_get_rowbytes(p,info)!=stride)png_error(p,"Unexpected channel layout");
    if(depth==16){
        pixels=calloc(f->h,stride);
        if(!pixels)png_error(p,"Frame allocation failed");
    }
    byte *src=pixels?pixels:f->data;
    for(int pass=0;pass<passes;pass++)for(unsigned y=0;y<f->h;y++)
        png_read_row(p,src+y*stride,NULL);
    png_read_end(p,NULL);
    png_charp name;int compression;
    png_bytep profile=NULL;png_uint_32 len=0;
    png_get_iCCP(p,info,&name,&compression,&profile,&len);
    if(len && !(color&PNG_COLOR_MASK_COLOR)){
        if(!convert_gray(f,src,depth,profile,len))clear_frame(f);
    }else if(!convert_rgb(f,src,4,depth==16?16:8,profile,len))clear_frame(f);
done:
    free(pixels);png_destroy_read_struct(&p,&info,NULL);
}

static void read_tif(const char *path,Frame *f){
    TIFFOpenOptions *opts=TIFFOpenOptionsAlloc();
    if(!opts)return;
    TIFFOpenOptionsSetMaxSingleMemAlloc(opts,300000000);
#ifdef _WIN32
    wchar_t file[32768];
    TIFF *t=wide_path(path,file)?TIFFOpenWExt(file,"r",opts):NULL;
#else
    TIFF *t=TIFFOpenExt(path,"r",opts);
#endif
    TIFFOpenOptionsFree(opts);
    if(!t)return;
    uint32_t w=0,h=0,len=0;
    uint16_t bits=0,channels=0,plane=0,model=0,orientation=1,kind=1;
    void *profile=NULL;
    TIFFGetField(t,TIFFTAG_IMAGEWIDTH,&w);
    TIFFGetField(t,TIFFTAG_IMAGELENGTH,&h);
    TIFFGetFieldDefaulted(t,TIFFTAG_BITSPERSAMPLE,&bits);
    TIFFGetFieldDefaulted(t,TIFFTAG_SAMPLESPERPIXEL,&channels);
    TIFFGetFieldDefaulted(t,TIFFTAG_PLANARCONFIG,&plane);
    TIFFGetFieldDefaulted(t,TIFFTAG_SAMPLEFORMAT,&kind);
    TIFFGetField(t,TIFFTAG_PHOTOMETRIC,&model);
    TIFFGetField(t,TIFFTAG_ORIENTATION,&orientation);
    TIFFGetField(t,TIFFTAG_ICCPROFILE,&len,&profile);
    if(!alloc_frame(f,w,h))goto done;
    if(model==PHOTOMETRIC_RGB&&plane==PLANARCONFIG_CONTIG&&kind==SAMPLEFORMAT_UINT&&
       (channels==3||channels==4)&&(bits==8||bits==16)&&!TIFFIsTiled(t)){
        size_t stride=(size_t)w*channels*(bits/8);
        byte *src=TIFFScanlineSize64(t)==stride?malloc(stride*h):NULL;
        int ok=src!=NULL;
        for(unsigned y=0;ok&&y<h;y++)ok=TIFFReadScanline(t,src+stride*y,y,0)>=0;
        uint16_t extras=0,*type=NULL;
        if(ok&&channels==4&&TIFFGetField(t,TIFFTAG_EXTRASAMPLES,&extras,&type)&&extras&&type[0]==EXTRASAMPLE_ASSOCALPHA){
            for(unsigned i=0;i<w*h*4;i+=4){
                uint16_t *s=(uint16_t*)src;
                unsigned alpha=bits==16?s[i+3]:src[i+3],max=bits==16?65535:255;
                if(alpha&&alpha<max)for(unsigned j=i;j<i+3;j++){
                    unsigned val=(bits==16?s[j]:src[j])*max/alpha;
                    if(val>max)val=max;
                    if(bits==16)s[j]=val;else src[j]=val;
                }
            }
        }
        if(!ok||!convert_rgb(f,src,channels,bits,profile,len))clear_frame(f);
        free(src);orient(f,orientation);
    }else{
        if(!TIFFReadRGBAImageOriented(t,w,h,(uint32_t*)f->data,ORIENTATION_TOPLEFT,1))clear_frame(f);
        manage(f,model==PHOTOMETRIC_RGB?profile:NULL,model==PHOTOMETRIC_RGB?len:0);
    }
done:
    TIFFClose(t);
}
