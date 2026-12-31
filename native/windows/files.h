#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <pthread.h>
static int wide_path(const char *path,wchar_t out[32768]){
    return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,out,32768);
}
static FILE *bv_input(const char *path){
    wchar_t file[32768];
    return wide_path(path,file)?_wfopen(file,L"rb"):NULL;
}
// Keep ownership of the stream on both successful and failed opens.
// DGifOpenFileHandle can consume a descriptor even on a malformed header.
static int gif_stream_read(GifFileType *gif,GifByteType *dst,int count){
    return count>0?(int)fread(dst,1,(size_t)count,(FILE*)gif->UserData):0;
}
static GifFileType *bv_gif_input(const char *path){
    FILE *stream=bv_input(path);
    if(!stream)return NULL;
    GifFileType *gif=DGifOpen(stream,gif_stream_read,NULL);
    if(!gif)fclose(stream);
    return gif;
}
static void bv_gif_finish(GifFileType *gif){
    FILE *stream=gif->UserData;
    DGifCloseFile(gif,NULL);
    fclose(stream);
}
static char *copy_path(const char *path,size_t n){
    if(!n||n>131072||memchr(path,0,n))return NULL;
    char *result=malloc(n+1);
    if(result){memcpy(result,path,n);result[n]=0;}
    return result;
}
#define strndup copy_path
