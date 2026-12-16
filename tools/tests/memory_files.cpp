#include <stdio.h>
#include "unk/sce-kernel-io.h"
extern "C" {
int64_t sceKernelLseek(int, int64_t, int);
int sceKernelUnlink(const char*);
int sceKernelRename(const char*, const char*);
int fseek(FILE*, long, int);
long ftell(FILE*);
int feof(FILE*);
int ferror(FILE*);
void clearerr(FILE*);
size_t fread(void*, size_t, size_t, FILE*);
}

#define REQUIRE(x) do { if (!(x)) return __LINE__; } while (0)
extern "C" int probe() {
    REQUIRE(!fopen("missing","r") && *__error() == 2);
    REQUIRE(!fopen("x","wb+b") && *__error() == 22);
    FILE* a = fopen("x","w+bx");
    REQUIRE(a && !fopen("x","wx") && *__error() == 17);
    REQUIRE(fwrite("abc",1,3,a) == 3 && ftell(a) == 3);
    FILE* b = fopen("x","a+");
    REQUIRE(b && fseek(b,1,0) == 0 && fwrite("XY",2,1,b) == 1 && ftell(b) == 5);
    REQUIRE(!fflush(nullptr) && !fflush(b));
    REQUIRE(!fseek(a,2,2) && fprintf(a,"%02d%c",7,0) == 3 && ftell(a) == 10);
    REQUIRE(fseek(a,-11,1) && ftell(a) == 10);
    REQUIRE(fseek(a,1,3) && ftell(a) == 10);
    REQUIRE(!fseek(a,0,0));
    char buf[1777];
    REQUIRE(fread(buf,3,4,a) == 3 && feof(a) && ftell(a) == 10);
    for (int i=0;i<6;++i) REQUIRE(buf[i] == "abcXY"[i]);
    REQUIRE(buf[6] == 0 && buf[7] == '0' && buf[8] == '7' && buf[9] == 0);
    REQUIRE(fwrite("!",1,1,b)==1 && !fread(buf,1,1,a) && feof(a));
    clearerr(a);
    REQUIRE(fread(buf,1,1,a)==1 && buf[0]=='!');
    REQUIRE(!fseek(a,-3,2) && !feof(a));
    REQUIRE(!fwrite(buf,2,size_t(-1),a) && ferror(a) && *__error() == 75);
    clearerr(a);
    REQUIRE(!ferror(a) && !fwrite(nullptr,0,999,a));
    REQUIRE(!remove("x") && remove("x") && !fopen("x","r"));
    FILE* fresh = fopen("x","w");
    REQUIRE(fresh && !fread(buf,1,1,fresh) && ferror(fresh));
    REQUIRE(fprintf(fresh,"%0600d",4) == 600);
    REQUIRE(!fclose(fresh));
    FILE* reader = fopen("x","rb");
    REQUIRE(reader && !fseek(reader,-2,2) && fread(buf,1,2,reader) == 2);
    REQUIRE(buf[0]=='0' && buf[1]=='4' && !fwrite(buf,1,2,reader) && ferror(reader));
    REQUIRE(fread(buf,1,2,a)==2 && buf[0]=='7' && !buf[1]);
    REQUIRE(!fclose(a) && !fclose(b) && !fclose(reader));
    FILE* trunc = fopen("x","w+");
    REQUIRE(trunc && !fseek(trunc,3,0) && fwrite("Y",1,1,trunc)==1);
    REQUIRE(!fseek(trunc,0,0) && fread(buf,1,4,trunc)==4);
    REQUIRE(!buf[0] && !buf[1] && !buf[2] && buf[3]=='Y');
    REQUIRE(fwrite(buf,1,1777,trunc)==0 && ferror(trunc) && *__error()==12);
    REQUIRE(ftell(trunc)==4 && !fclose(trunc) && !remove("x"));
    REQUIRE(unsigned(sceKernelUnlink("missing"))==0x80020002u);
    REQUIRE(sceKernelOpen("x",1,0)<0);
    int w = sceKernelOpen("x",0x601,0x1ff);
    REQUIRE(w>0 && sceKernelWrite(w,"ab",2)==2);
    int r = sceKernelOpen("x",0,0);
    REQUIRE(r>0 && r!=w && sceKernelRead(r,buf,4)==2 && buf[1]=='b');
    REQUIRE(sceKernelRead(r,buf,1)==0 && sceKernelWrite(w,"c",1)==1);
    REQUIRE(sceKernelRead(r,buf,1)==1 && buf[0]=='c');
    REQUIRE(sceKernelRead(w,buf,1)<0 && sceKernelWrite(r,buf,1)<0);
    REQUIRE(sceKernelRead(r,nullptr,1)<0 && sceKernelWrite(w,nullptr,1)<0);
    REQUIRE(sceKernelLseek(r,1,1)<0 && sceKernelLseek(r,-1,0)<0);
    REQUIRE(sceKernelLseek(r,1,0)==1 && sceKernelRead(r,buf,99)==2);
    Unk_KernelStat st;
    REQUIRE(!sceKernelStat("x",&st) && st.size==3 && st.mtime.tv_sec==123456);
    Unk_KernelTimeval times[2] = {{0,0},{88,765432}};
    REQUIRE(!sceKernelUtimes("x",times));
    times[1].tv_usec=1000000;
    REQUIRE(sceKernelUtimes("x",times)<0);
    FILE* old = fopen("old","w+");
    REQUIRE(old && fwrite("old!",1,4,old)==4 && !fseek(old,0,0));
    REQUIRE(!sceKernelRename("x","old") && !sceKernelRename("old","old"));
    REQUIRE(sceKernelStat("x",&st)<0 && !sceKernelStat("old",&st));
    REQUIRE(st.mtime.tv_sec==88 && st.mtime.tv_nsec==765432000 && st.size==3);
    REQUIRE(fread(buf,1,10,old)==4 && buf[0]=='o' && !fclose(old));
    FILE* live = fopen("old","r");
    REQUIRE(live && !sceKernelUnlink("old") && fread(buf,1,10,live)==3 && buf[2]=='c');
    REQUIRE(!fclose(live) && sceKernelWrite(w,"d",1)==1 && sceKernelRead(r,buf,1)==1 && buf[0]=='d');
    REQUIRE(!sceKernelClose(w) && !sceKernelClose(r));
    REQUIRE(sceKernelClose(w)<0 && sceKernelRead(r,buf,1)<0);
    return 0;
}
