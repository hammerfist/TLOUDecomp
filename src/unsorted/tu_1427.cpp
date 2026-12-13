// TU 1427, 0xc1ba70..0xc1d125, 14 functions. No source path string.
// Module inferred from neighbouring ndlib/net units.
#include "unk/nd-tu-statics.h"
#include "unk/net-tu1427.h"

// @func 0x00c1ba70 sym=_ZL11sub_0c1ba70PcmPKcz
// @func 0x00c1bb30 sym=_ZL11sub_0c1bb30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c1ba70,sub_0c1bb30)

using namespace Unk_LanHost;

// @func 0x00c1bc50
Unk_0c1bc50::Unk_0c1bc50()
{
    State* s=(State*)this;
    new (&s->listener) Unk_9a7fb0;
    for (Member& m:s->members)
        new (&m.socket) Unk_9a7fb0;
    s->next=1;
    for (Member& m:s->members) {
        m.active=0;
        m.bytes=0;
    }
    memset(s->addresses,0xff,sizeof s->addresses);
}

// @func 0x00c1be90
Member* sub_0c1be90(Host* host,const Unk_NetAddress* address)
{
    for (Member& m:((State*)host)->members)
        if (m.active && m.socket.m_addr.ip==address->ip && m.socket.m_addr.port==address->port)
            return &m;
    return nullptr;
}

// @func 0x00c1bee0
Member* sub_0c1bee0(Host* host,const Unk_9a7fb0* socket)
{
    State* s=(State*)host;
    for (Member& m:s->members) {
        if (m.active) continue;
        m.socket.m_sock=socket->m_sock;
        m.socket.m_addr.ip=socket->m_addr.ip;
        m.socket.m_addr.port=socket->m_addr.port;
        memcpy(&m.socket.field_20,&socket->field_20,0x28);
        m.active=1;
        m.joined=0;
        m.number=s->next++;
        m.bytes=0;
        return &m;
    }
    return nullptr;
}

// @func 0x00c1c120
int Unk_0c1bc50::sub_0c1c120(int,uint32_t,int)
{
    // Verified xor eax,eax / ret in this build.
    return 0;
}

// @func 0x00c1c130
bool Unk_0c1bc50::sub_0c1c130() const
{
    return field_60==1;
}

// @func 0x00c1c140
void Unk_0c1bc50::sub_0c1c140()
{
    State* s=(State*)this;
    s->mode=0;
    for (Member& m:s->members) {
        if (m.active) {
            m.socket.sub_09a82f0();
            m.active=0;
        }
    }
    s->listener.sub_09a82f0();
}

// @func 0x00c1c330
int sub_0c1c330(Host* host,const void* bytes,uint32_t len,const Member* except)
{
    for (Member& m:((State*)host)->members)
        if (&m!=except && ready(m))
            m.socket.sub_09a8640(bytes,len,true);
    return 0;
}

// @func 0x00c1c3c0
int sub_0c1c3c0(Host* host)
{
    State* s=(State*)host;
    Unk_9a7fb0Socket client;
    Unk_NetAddress peer;
    sub_0c83080(&client.data);
    sub_0c82fe0(&peer);
    s->listener.sub_09a8360(&client,&peer);

    for (Member& m:s->members) {
        if (!m.active) continue;
        int selected=m.socket.sub_09a8340();
        if (!selected) continue;
        int received=0;
        if (selected>0) {
            received=m.socket.sub_09a8680(m.buffer+m.bytes,0x800-m.bytes,true);
            m.bytes+=received;
        }
        if (!received) {
            Left msg;
            msg.header.type=0xcb;
            msg.header.session=s->session;
            msg.header.number=m.number;
            msg.id=m.id;
            sub_0c1c330(host,&msg,sizeof msg,&m);
            m.socket.sub_09a82f0();
            m.active=0;
            continue;
        }

        uint8_t* p=m.buffer;
        while (m.bytes) {
            const int before=m.bytes;
            uint32_t type=word(p);
            int consumed;
            if (type==0xcd && before>=0x50) {
                m.size=word(p+4);
                memcpy(m.data,p+16,64);
                Update msg;
                msg.header.type=0xce;
                msg.header.session=s->session;
                msg.header.number=m.number;
                msg.size=m.size;
                memcpy(msg.data,p+16,64);
                sub_0c1c330(host,&msg,sizeof msg,&m);
                consumed=0x50;
            } else if (type==0xd1 && before>=0x10) {
                for (Member& target:s->members) {
                    if (ready(target) && target.number==word(p+4)) {
                        sub_0c1ce90(host,&target.socket.m_addr);
                        Header msg;
                        msg.type=0xcc;
                        memcpy(&msg.session,p+8,8);
                        target.socket.sub_09a8640(&msg,sizeof msg,true);
                        break;
                    }
                }
                consumed=0x10;
            } else if (type==0xcf && before>=0x80) {
                bool duplicate=false;
                for (Member& other:s->members) {
                    if (ready(other) && !strcmp((const char*)p+16,other.id.data)) {
                        duplicate=true;
                        break;
                    }
                }
                if (!duplicate) {
                    m.kind=word(p+4);
                    memcpy(&m.id,p+16,sizeof m.id);
                    m.joined=1;
                    m.flag=p[0x34];
                    m.size=word(p+0x38);
                    memcpy(m.data,p+0x3c,64);
                }
                Roster roster;
                for (int i=0;i<10;i++)
                    sub_0c82fe0(&roster.entries[i].address);
                roster.header.type=0xc9;
                roster.header.session=duplicate ? 0 : s->session;
                roster.field10=s->field04;
                roster.count=0;
                if (!duplicate) {
                    for (Member& other:s->members)
                        if (ready(other))
                            encode(roster.entries[roster.count++],other,&other==&m);
                }
                m.socket.sub_09a8640(&roster,0x518,true);
                if (!duplicate) {
                    Joined msg;
                    sub_0c82fe0(&msg.record.address);
                    msg.header.type=0xca;
                    msg.header.session=s->session;
                    encode(msg.record,m,false);
                    sub_0c1c330(host,&msg,sizeof msg,&m);
                }
                consumed=0x80;
            } else {
                break;
            }
            int remaining=m.bytes-consumed;
            memmove(p,p+consumed,remaining);
            m.bytes=remaining;
            if (before==remaining) break;
        }
    }
    return 0;
}

// @func 0x00c1ce90
int sub_0c1ce90(Host* host,const Unk_NetAddress* address)
{
    for (int32_t& slot:((State*)host)->addresses) {
        if (slot==0) {
            slot=(int32_t)address->ip;
            return 0;
        }
    }
    return -1;
}

// @func 0x00c1cfb0
int Unk_0c1bc50::sub_0c1cfb0()
{
    if (field_60==1)
        sub_0c1c3c0(this);
    return 0;
}

// @func 0x00c1cfd0
uint16_t Unk_0c1bc50::sub_0c1cfd0() const
{
    uint16_t total=0;
    for (const Member& m:((const State*)this)->members)
        total+=m.active;
    return total;
}

// @func 0x00c1d060
int sub_0c1d060(const Host* host,const Unk_NetAddress* address)
{
    for (int32_t slot:((const State*)host)->addresses)
        if ((uint64_t)(int64_t)slot==address->ip)
            return 1;
    return 0;
}
