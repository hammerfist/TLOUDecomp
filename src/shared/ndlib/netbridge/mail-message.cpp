// TU 1053, remaining ten mail.cpp functions. Address references keep
// the original contact list and server configuration outside the source.
#include "unk/nd-tu-statics.h"
#include "unk/net-tu1053.h"

// @func 0x009adc70 sym=_ZL11sub_09adc70PcmPKcz
// @func 0x009add30 sym=_ZL11sub_09add30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09adc70,sub_09add30)

using namespace Unk_Mail;

// @func 0x009ade50
void sub_09ade50(const char* to,const char* subject,uint64_t sender,uint64_t replyAddress)
{
    for (int attempts=1;;++attempts) {
        if (!g_1700590 && __sync_bool_compare_and_swap(&g_1700590,0,~uint64_t(0))) break;
        if (attempts>10000) sub_0c823f0(1);
        __builtin_ia32_pause();
    }
    __builtin_ia32_lfence();
    if (!sub_000ddb0()) return;
    RECON_ASSERT(!active(),"g_mailState == kMailIdle",MAIL_PATH,"beginMail",0xac);
    char from[1024],reply[256],buffer[4096],response[4096];
    strcpy(from,sender?(const char*)sender:g_1152d64);
    Unk_NetAddress addr;
    sub_0c82fe0(&addr);
    if (ResolveAddressByName(&addr,g_15248e0,25)) {
        printf("Error resolving mail server name '%s'\n",g_15248e0);
        return;
    }
    if (CreateSocket(&g_1700578,0)) {
        puts("Error creating socket to mail serevr");
        return;
    }
    sub_0c83f70(&g_1700578,&addr);
    if (!sub_0c83090(&g_1700578)) {
        puts("Error connecting to mail server");
        return;
    }
    int size=receive(response);
    if (strncmp(response,"220 ",4)) {
        printf("<MAIL> Error receiving connection message.{%s}\n",response);
        if (size<0) {
            int error=sub_0c833a0();
            printf("<MAIL> Error %d (size=%d): %s\n",error,size,sub_0c83410(sub_0c833a0()));
        }
        sub_0c83e40(&g_1700578);
        return;
    }
    transmit("HELO\r\n");
    receive(response);
    snprintf(buffer,4096,"MAIL FROM:%s\r\n",from);
    transmit(buffer);
    receive(response);
    if (strncmp(response,"250 ",4)) {
        printf("<MAIL> Error sending FROM message.\nSEND={%s}\nRECV={%s}\n",buffer,response);
        return;
    }
    reply[0]=0;
    if (replyAddress) sprintf(reply,(const char*)replyAddress);
    const char* address=to;
    do {
        auto* next=strchr(address+1,';');
        if (next) {
            int len=int(next-address);
            strcpy(buffer,"RCPT TO:");
            memcpy(buffer+8,address,len);
            strcpy(buffer+8+len,"\r\n");
            if (!reply[0]) {
                memcpy(reply,address,len);
                reply[len]=0;
            }
        } else {
            snprintf(buffer,4096,"RCPT TO:%s\r\n",address);
            if (!reply[0]) strcpy(reply,address);
        }
        exchange(buffer,response,"250 ","RCPT");
        address=next?next+1:nullptr;
    } while (address);
    exchange("DATA\r\n",response,"354 ","DATA");
    int n=snprintf(buffer,4096,"From: %s\r\n",from);
    n+=snprintf(buffer+n,4096-n,"To: %s\r\n",to);
    n+=snprintf(buffer+n,4096-n,"Reply-to: %s\r\n",reply);
    n+=snprintf(buffer+n,4096-n,"Subject: %s\r\n",subject);
    n+=snprintf(buffer+n,4096-n,"MIME-Version: 1.0\r\n");
    snprintf(buffer+n,4096-n,"Content-Type: multipart/mixed; boundary=frontier_nextentry\r\n");
    transmit(buffer);
    g_17005b0=1;
}

// @func 0x009ae6e0
void sub_09ae6e0(const char* text,uint32_t length,uint64_t html)
{
    if (!active()) return;
    char buffer[4096];
    int n=snprintf(buffer,4096,"\r\n--frontier_nextentry\r\nContent-Type: text/%s; charset=us-ascii\r\n"
                   "Content-Disposition: inline\r\n\r\n",uint8_t(html)?"html":"plain");
    for (uint32_t pos=0;pos<length;) {
        uint32_t used=0;
        int chunk=int(length-pos);
        n+=sub_09ae880(buffer+n,4096-n,text+pos,chunk>256?256:chunk,&used);
        pos+=used;
        sub_0c83690(&g_1700578,buffer,n);
        n=0;
    }
    snprintf(buffer+n,4096-n,"\r\n");
    transmit(buffer);
}

// @func 0x009ae880
int sub_09ae880(char* out,int capacity,const char* input,int length,uint32_t* consumed)
{
    int n=0,i=0;
    char previous=0;
    while (n<capacity-2 && i<length) {
        char c=input[i++];
        if (previous!='\r' && c=='\n') {
            RECON_ASSERT(n<capacity,"outputOffset < outputBufSize",MAIL_PATH,"add_crlf",0x91);
            out[n++]='\r';
        }
        RECON_ASSERT(n<capacity,"outputOffset < outputBufSize",MAIL_PATH,"add_crlf",0x95);
        out[n++]=c;
        previous=c;
    }
    if (consumed) *consumed=i;
    return n;
}

// @func 0x009ae9b0
void sub_09ae9b0(const uint8_t* bytes,uint32_t size,const char* name,int type,char** id)
{
    if (!bytes || !size || !name) return;
    if (!active()) {
        if (id) *id=nullptr;
        return;
    }
    if (id && g_17005b4<5) {
        *id=g_17005c0[g_17005b4++];
        snprintf(*id,64,"%d.%llx@%s",*(int*)((uint8_t*)g_1524a70.field_18+0x130),
                 (unsigned long long)*id,user());
        (*id)[63]=0;
    }
    char buffer[4096];
    int n=snprintf(buffer,4096,"\r\n--frontier_nextentry\r\n");
    if (type==0) n+=snprintf(buffer+n,4096-n,"Content-Type: text/plain; charset=us-ascii\r\n");
    else if (type==1) {
        n+=snprintf(buffer+n,4096-n,"Content-Type: image/jpeg\r\n");
        n+=snprintf(buffer+n,4096-n,"Content-Transfer-Encoding: base64\r\n");
    } else RECON_ASSERT(false,"false",MAIL_PATH,"addMailAttachment",0x19e);
    n+=snprintf(buffer+n,4096-n,"Content-Disposition: attachment; filename=%s\r\n",name);
    if (id && *id) n+=snprintf(buffer+n,4096-n,"Content-ID: <%s>\r\n",*id);
    n+=snprintf(buffer+n,4096-n,"\r\n");
    sub_0c83690(&g_1700578,buffer,n);
    for (uint32_t offset=0;offset<size;) {
        int left=int(size-offset);
        uint32_t used;
        if (type) {
            used=left>48?48:left;
            n=encode(buffer,bytes+offset,used);
        } else n=sub_09ae880(buffer,4096,(const char*)bytes+offset,left>4096?4096:left,&used);
        offset+=used;
        sub_0c83690(&g_1700578,buffer,n);
    }
    transmit("\r\n");
}

// @func 0x009af050
void sub_09af050()
{
    char response[4096];
    if (active()) exchange("\r\n--frontier_nextentry--\r\n\r\n.\r\n",response,"250 ","text");
    transmit("QUIT\r\n");
    Receive(&g_1700578,response,sizeof(response));
    sub_09af280();
}

// @func 0x009af280
void sub_09af280()
{
    sub_0c83e40(&g_1700578);
    g_17005b0=0;
    g_17005b4=0;
    __builtin_ia32_sfence();
    __atomic_exchange_n(&g_1700590,0,__ATOMIC_SEQ_CST);
}

// @func 0x009af2b0
void sub_09af2b0(uint32_t category,void*,const char* expr,const char* file,int line,
                  const char* function,const char* info,bool extra)
{
    if (((uint8_t*)g_1524a70.field_00)[0x2e7d] || g_15248e8<=0) return;
    --g_15248e8;
    char text[4096];
    int n=snprintf(text,sizeof(text),
        "\n******************************************************************************\n"
        "*** ASSERTION: %s\n***      Info: %s\n***\n***  Function: %s\n***      File: %s\n***      Line: %d\n"
        "******************************************************************************\n\n",expr,info,function,file,line);
    if (g_1700570) {
        Unk_AllocContext ctx={8};
        auto* allocator=sub_0c7d170(&ctx);
        if (((bool(*)(Unk_Allocator*))allocator->vtbl->slot_50[2])(allocator)) {
            PushAllocator(&ctx,"",0,"");
            n+=g_1700570(text+n,n>=4096?0:4096-n,extra);
            PopAllocator();
        }
    }
    text[n>4095?4095:n]=0;

    // Jump table 0x1152c88. Some categories also use the common recipients.
    static const char* const subjects[]={
        "[MAIL ASSERT - PAT]",
        "[MAIL ASSERT - FRAME]",
        "[MAIL ASSERT - Player]",
        "[MAIL ASSERT - Melee]",
        "[MAIL ASSERT - Physics]",
        "[MAIL ASSERT - Animation]",
        "[MAIL ASSERT - AnimationStep]",
        "[MAIL ASSERT - Nav]",
        "[MAIL ASSERT - Net Level]",
        "[MAIL ASSERT - Net Stats]",
        "[MAIL ASSERT - Water]",
        "[MAIL ASSERT - Swim]",
        "[MAIL ASSERT - Sidbot]",
        "[MAIL ASSERT - Missing Audio File]",
        "[MAIL ASSERT - Out of Memory]",
        "[MAIL ASSERT - Simple NPC]",
        "[MAIL ASSERT - Subtitle]",
        "[MAIL ASSERT - Gesture]",
        "[MAIL ASSERT - Audio]",
        "[MAIL ASSERT - Streaming Textures]",
        "[MAIL ASSERT - FileSystem]",
    };
    static const char* const addresses[]={
        g_1153221,
        nullptr,
        nullptr,
        g_1153281,
        g_11532e2,
        g_115331c,
        g_1153356,
        g_1153383,
        g_11533b7,
        g_11533ef,
        g_1153421,
        g_1153440,
        g_115331c,
        g_11534c8,
        nullptr,
        g_115351b,
        g_1153551,
        g_1153583,
        g_11535b8,
        g_1153221,
        g_1153615,
    };
    const char* title=category<21?subjects[category]:"[MAIL ASSERT - UNKNOWN]";
    if (category<21 && addresses[category]) report(addresses[category],title,text);
    if (category==3) {
        report(g_115329a,title,text);
        char address[256];
        snprintf(address,255,g_11532b8,user());
        report(address,title,text);
    } else if (category==16) report(g_1153440,title,text);
    else if (category!=7 && (category<=11 || category==14 || category>20)) {
        if (category==10) {
            report(g_1153440,title,text);
            report(g_115345b,title,text);
        }
        report(g_115351b,title,text);
        report(g_1153630,title,text);
    }
    sub_0c86b20();
}

// @func 0x009af750
void sub_09af750()
{
    sub_0c83080(&g_1700578);
    __atomic_exchange_n(&g_1700590,0,__ATOMIC_SEQ_CST);
    g_17005a0=0;
}
