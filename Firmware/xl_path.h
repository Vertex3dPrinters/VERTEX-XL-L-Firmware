#pragma once
#include <stdint.h>

struct XlPathPoint {
    int32_t x, y;
    float z;
    int32_t e;
    uint16_t sequence;
    int32_t physical_z;
};

inline void xl_path_encode(const uint8_t bytes[22], char result[32]) {
    uint8_t cursor=0;
    for (uint8_t i=0;i<22;i+=3) {
        uint32_t word=uint32_t(bytes[i])<<16;
        if (i+1<22) word|=uint16_t(bytes[i+1])<<8;
        if (i+2<22) word|=bytes[i+2];
        for (uint8_t j=0;j<4;++j) {
            uint8_t n=(word>>(18-6*j))&63;
            result[cursor++]=i+j-1>=22 ? '=' : n<26 ? 'A'+n : n<52 ? 'a'+n-26 : n<62 ? '0'+n-52 : n==62 ? '+' : '/';
        }
    }
}

// One ISR producer and one main-loop consumer; never overwrite unread points.
class XlPathQueue {
    XlPathPoint points[8];
    volatile uint8_t head = 0, tail = 0;
    uint16_t sequence = 0;
public:
    void push(int32_t x, int32_t y, float z, int32_t e, int32_t physical_z=0) {
        uint8_t next = (head+1)&7;
        ++sequence;
        if (next == tail) return;
        points[head] = {x,y,z,e,sequence,physical_z};
#ifdef __GNUC__
        __asm__ __volatile__("" ::: "memory");
#endif
        head = next;
    }
    bool pop(XlPathPoint &point) {
        if (head == tail) return false;
        point = points[tail];
#ifdef __GNUC__
        __asm__ __volatile__("" ::: "memory");
#endif
        tail = (tail+1)&7;
        return true;
    }
};

#ifdef VERTEX_XL
extern volatile bool xl_path_enabled;
extern XlPathQueue xl_path_queue;
void xl_path_report();
#endif
