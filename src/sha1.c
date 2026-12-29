#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "sha1.h"

static uint32_t rotl(uint32_t x, int n)
{
    return (x << n) | (x >> (32 - n));
}

void sha1(const unsigned char *data, size_t len, unsigned char out[20])
{
    uint32_t h0 = 0x67452301;
    uint32_t h1 = 0xEFCDAB89;
    uint32_t h2 = 0x98BADCFE;
    uint32_t h3 = 0x10325476;
    uint32_t h4 = 0xC3D2E1F0;

    size_t padded_len = ((len + 8) / 64 + 1) * 64;
    unsigned char *buffer = malloc(padded_len);
    if (buffer == NULL)
        return;

    memset(buffer, 0, padded_len);
    memcpy(buffer, data, len);

    buffer[len] = 0x80;
    uint64_t bit_length = len * 8;
    for (int i = 0; i < 8; i++)
    {
        buffer[padded_len - 1 - i] = (bit_length >> (8 * i)) & 0xFF;
    }

    uint32_t w[80];
    for (size_t off = 0; off < padded_len; off += 64)
    {
        for (int t = 0; t < 16; t++)
        {
            const unsigned char *p = buffer + off + t * 4;
            w[t] = ((uint32_t)p[0] << 24) |
                   ((uint32_t)p[1] << 16) |
                   ((uint32_t)p[2] << 8) |
                   (uint32_t)p[3];
        }
        for (int t = 16; t < 80; t++)
        {
            w[t] = rotl(w[t - 3] ^ w[t - 8] ^ w[t - 14] ^ w[t - 16], 1);
        }

        uint32_t a = h0;
        uint32_t b = h1;
        uint32_t c = h2;
        uint32_t d = h3;
        uint32_t e = h4;
        uint32_t f, k;

        for (int t = 0; t < 80; t++)
        {
            if (t >= 0 && t < 20)
            {
                f = (b & c) | (~b & d);
                k = 0x5A827999;
            }
            else if (t >= 20 && t < 40)
            {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            }
            else if (t >= 40 && t < 60)
            {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            }
            else if (t >= 60 && t < 80)
            {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }

            uint32_t temp = rotl(a, 5) + f + e + k + w[t];
            e = d;
            d = c;
            c = rotl(b, 30);
            b = a;
            a = temp;
        }
        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
        h4 += e;
    }
    uint32_t h[5] = {h0, h1, h2, h3, h4};
    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            out[i * 4 + j] = (h[i] >> (24 - 8 * j)) & 0xFF;
        }
    }
    free(buffer);
}
