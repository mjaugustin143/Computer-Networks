#include "head.h"

int main()
{
    struct Frame f[MAX_FRAMES];
    int nframe = readFile("input.txt", f);
    bitStuff(f, nframe);
    bitDestuff("bitstuff.txt");
    nframe = readFile("input.txt", f);
    byteStuff(f,nframe);
    byteDestuff("bytestuff.txt");
    return 0;
}