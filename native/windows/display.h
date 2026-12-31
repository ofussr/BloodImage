static pthread_once_t profile_once=PTHREAD_ONCE_INIT;
static cmsHPROFILE monitor;
static HMONITOR screen;
static void find_monitor(void){
    wchar_t file[32768];
    DWORD len=32768;
    DWORD override=GetEnvironmentVariableW(L"BLOODVIEWER_ICC",file,len);
    if(override>=len)return;
    if(!override){
        if(!screen)screen=MonitorFromPoint((POINT){0,0},MONITOR_DEFAULTTOPRIMARY);
        MONITORINFOEXW info={.cbSize=sizeof info};
        if(!GetMonitorInfoW(screen,(MONITORINFO*)&info))return;
        HDC dc=CreateDCW(L"DISPLAY",info.szDevice,NULL,NULL);
        if(!dc)return;
        BOOL ok=GetICMProfileW(dc,&len,file);
        DeleteDC(dc);
        if(!ok)return;
    }
    FILE *in=_wfopen(file,L"rb");
    if(!in)return;
    long size=fseek(in,0,SEEK_END)?0:ftell(in);
    rewind(in);
    void *bytes=size>0&&size<=16777216?malloc(size):NULL;
    if(bytes&&fread(bytes,1,size,in)==(size_t)size)monitor=cmsOpenProfileFromMem(bytes,size);
    free(bytes);
    fclose(in);
    if(monitor&&cmsGetColorSpace(monitor)!=cmsSigRgbData){cmsCloseProfile(monitor);monitor=NULL;}
}
// Called only after decode workers have joined.
int bv_monitor(int32_t x,int32_t y){
    pthread_once(&profile_once,find_monitor);
    HMONITOR next=MonitorFromPoint((POINT){x,y},MONITOR_DEFAULTTONEAREST);
    if(next==screen||GetEnvironmentVariableW(L"BLOODVIEWER_ICC",NULL,0))return 0;
    screen=next;
    int had=monitor!=NULL;
    if(monitor)cmsCloseProfile(monitor);
    monitor=NULL;
    find_monitor();
    return had||monitor!=NULL;
}
