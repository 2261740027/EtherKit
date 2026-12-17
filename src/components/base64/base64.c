#include "base64.h"
#include <string.h>

static const char g_b64_enc_table[65] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static int b64_dec_val(char c)
{
    if ((c >= 'A') && (c <= 'Z')) { return c - 'A'; }
    if ((c >= 'a') && (c <= 'z')) { return c - 'a' + 26; }
    if ((c >= '0') && (c <= '9')) { return c - '0' + 52; }
    if ('+' == c)                 { return 62; }
    if ('/' == c)                 { return 63; }
    return -1;
}

int base64_encode(const void * data, unsigned int len, char * out, uint8_t term)
{
    const uint8_t * src = (const uint8_t *) data;
    unsigned int    i   = 0U;
    unsigned int    o   = 0U;

    while (i < len)
    {
        uint32_t a = src[i++];
        uint32_t b = (i < len) ? src[i++] : 0U;
        uint32_t c = (i < len) ? src[i++] : 0U;

        uint32_t triple = (a << 16) | (b << 8) | c;

        out[o++] = g_b64_enc_table[(triple >> 18) & 0x3FU];
        out[o++] = g_b64_enc_table[(triple >> 12) & 0x3FU];
        out[o++] = ((i > len) && ((len % 3U) == 1U)) ? '=' : g_b64_enc_table[(triple >> 6) & 0x3FU];
        out[o++] = (i > len) ? '=' : g_b64_enc_table[triple & 0x3FU];
    }

    if (0U != term)
    {
        out[o] = '\0';
    }

    return (int) o;
}

int base64_decode_len(const char * str)
{
    size_t len = strlen(str);
    size_t pad = 0U;

    if ((len >= 1U) && ('=' == str[len - 1U])) { pad++; }
    if ((len >= 2U) && ('=' == str[len - 2U])) { pad++; }

    return (int) (((len / 4U) * 3U) - pad);
}

int base64_decode(const char * src, void * dst)
{
    uint8_t * out = (uint8_t *) dst;
    size_t    len = strlen(src);
    size_t    i   = 0U;
    size_t    o   = 0U;

    if (0U != (len % 4U))
    {
        return -1;
    }

    while (i < len)
    {
        int v0 = b64_dec_val(src[i]);
        int v1 = b64_dec_val(src[i + 1U]);
        int v2 = ('=' == src[i + 2U]) ? 0 : b64_dec_val(src[i + 2U]);
        int v3 = ('=' == src[i + 3U]) ? 0 : b64_dec_val(src[i + 3U]);

        if ((v0 < 0) || (v1 < 0) || (v2 < 0) || (v3 < 0))
        {
            return -1;
        }

        uint32_t triple = ((uint32_t) v0 << 18) |
                          ((uint32_t) v1 << 12) |
                          ((uint32_t) v2 << 6)  |
                          (uint32_t) v3;

        out[o++] = (uint8_t) ((triple >> 16) & 0xFFU);
        if ('=' != src[i + 2U])
        {
            out[o++] = (uint8_t) ((triple >> 8) & 0xFFU);
        }
        if ('=' != src[i + 3U])
        {
            out[o++] = (uint8_t) (triple & 0xFFU);
        }

        i += 4U;
    }

    return (int) o;
}
