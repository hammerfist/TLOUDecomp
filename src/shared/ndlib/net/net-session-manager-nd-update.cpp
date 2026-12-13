// TU 1033: receive loop of net-session-manager-nd.cpp. Dispatch table
// 0x1150120, input bytes at +0x23838. The original transforms fields
// in place before checking for a complete message.
#include "unk/net-tu1033.h"
using namespace Unk_SessionUpdate;

// @func 0x0099cd00
int32_t Unk_NdSessionManager::vf_18()
{
    if (g_16f12d0) return 0;
    int32_t ready=field_24840.sub_09a8340();
    if (ready<0) return -1;
    if (seconds()>field_24838) {
        uint32_t heartbeat=sub_0c84060(0x145);
        field_24840.sub_09a8640(&heartbeat,4,true);
        field_24838=seconds()+30.f;
    }
    if (!ready) return 0;

    uint8_t* msg=pad_23838;
    auto& count=field_23834;
    int32_t received=field_24840.sub_09a8680(msg+count,0x1000-count,true);
    if (!received) return -1;
    count+=received;
    uint64_t stamp;
    sub_09a2760(&stamp);
    while (count) {
        uint32_t type=sub_0c84060(at<uint32_t>(msg,0));
        uint32_t before=count;
        int32_t size;
        switch (type) {
        case 0x131:
            pulse();
            sub_099dc00(msg);
            size=0xa0;
            if (count>=0xa0) size+=0x68*at<uint16_t>(msg,0x1a);
            if (int32_t(count)<size) return 0;
            joined(msg,stamp);
            break;
        case 0x136:
            pulse();
            sub_099dcc0(msg);
            size=16;
            if (count>=16) size+=56*at<uint32_t>(msg,12);
            if (int32_t(count)<size) return 0;
            searchResult(msg);
            break;
        case 0x132: case 0x134: case 0x138: case 0x139:
        case 0x13b: case 0x13d: case 0x13f: case 0x141: case 0x144: {
            pulse();
            at<uint32_t>(msg,0)=sub_0c84060(at<uint32_t>(msg,0));
            size=16;
            if (type==0x132 || type==0x134) {
                at<uint32_t>(msg,4)=sub_0c84060(at<uint32_t>(msg,4));
                int offset=type==0x132?52:16;
                at<uint16_t>(msg,offset)=sub_0c84050(at<uint16_t>(msg,offset));
                size=type==0x132?120:24;
            } else if (type==0x13b || type==0x13d || type==0x141) {
                at<uint16_t>(msg,4)=sub_0c84050(at<uint16_t>(msg,4));
                if (type==0x13b) size=80;
            } else if (type==0x144) size=144;
            if (int32_t(count)<size) return 0;
            if (type==0x139) pulse();
            auto* room=sub_099c870(at<uint64_t>(msg,8));
            if (!room) break;
            switch (type) {
            case 0x132:
                addMember(room,msg+16,stamp,false,false);
                break;
            case 0x134:
                if (auto* member=sub_099fdb0(room,at<uint16_t>(msg,16)))
                    sub_09a0b10(room,member);
                break;
            case 0x138: case 0x139:
                room->vf_58();
                if (type==0x138) room->vf_60();
                room->field_18=0;
                sub_099f380(room);
                room->vf_40();
                break;
            case 0x13b:
                if (auto* member=sub_099fdb0(room,at<uint16_t>(msg,4))) {
                    member->field_f8=msg[6];
                    memcpy(member->field_fc,msg+16,member->field_f8);
                }
                break;
            case 0x13d:
                room->field_1a98=at<uint16_t>(msg,4);
                room->vf_68();
                break;
            case 0x13f:
                room->field_1a9c=(msg[4]&1)!=0;
                room->field_1a9d=(msg[4]&8)!=0;
                break;
            case 0x141:
                room->field_200=at<uint16_t>(msg,4);
                break;
            case 0x144:
                strcpy(room->field_20,(char*)msg+16);
                break;
            }
            break;
        }
        default:
            return 0;
        }
        uint32_t remaining=count-size;
        memcpy(msg,msg+size,remaining);
        count=remaining;
        if (before==remaining) break;
    }
    return 0;
}
