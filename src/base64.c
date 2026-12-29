#include <stdlib.h>
#include "base64.h"

void base64_encode(const unsigned char *in, size_t len, char *out)
{
    static const char base64_alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    size_t i = 0;
    size_t j = 0;
    while (i + 2 < len)
    {
        unsigned char b0 = in[i];
        unsigned char b1 = in[i + 1];
        unsigned char b2 = in[i + 2];

        unsigned char g0 = b0 >> 2;
        unsigned char g1 = ((b0 & 0x03) << 4) | (b1 >> 4);
        unsigned char g2 = ((b1 & 0x0F) << 2) | (b2 >> 6);
        unsigned char g3 = b2 & 0x3F;

        out[j] = base64_alphabet[g0];
        out[j + 1] = base64_alphabet[g1];
        out[j + 2] = base64_alphabet[g2];
        out[j + 3] = base64_alphabet[g3];
        i += 3;
        j += 4;
    }
    size_t bytes_left = len - i;
    switch (bytes_left)
    {
    case 1:
    {
        unsigned char b0 = in[i];
        out[j] = base64_alphabet[b0 >> 2];
        out[j + 1] = base64_alphabet[(b0 & 0x03) << 4];
        out[j + 2] = '=';
        out[j + 3] = '=';
        j += 4;
        break;
    }
    case 2:
    {
        unsigned char b0 = in[i];
        unsigned char b1 = in[i + 1];
        out[j] = base64_alphabet[b0 >> 2];
        out[j + 1] = base64_alphabet[(b0 & 0x03) << 4 | (b1 >> 4)];
        out[j + 2] = base64_alphabet[(b1 & 0x0F) << 2];
        out[j + 3] = '=';
        j += 4;
        break;
    }
    default:
        break;
    }
    out[j] = '\0';
}
