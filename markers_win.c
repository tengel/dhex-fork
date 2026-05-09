#include <string.h>
#include <locale.h>
#include "markers_win.h"
#include "output.h"
#include "input.h"

static const char* HL_DATATYPE_STR[] = {"none", "int8", "int16", "int32", "int64",
                                        "uint8", "uint16", "uint32", "uint64",
                                        "float16", "float32", "float64"};
static const char* HL_BYTEORDER_STR[] = {" ", "<", ">"};
static const unsigned int HL_DATATYPE_LEN[] = {0, 1, 2, 4, 8, 1, 2, 4, 8};

char* convertFloat(const uint8_t* raw, unsigned int len, hldatatype dtype,
                   hlbyteorder endian)
{
    static char sBuf[40] = "?";
    float value = 0;
    int lenM;
    int bias;
    uint64_t e;
    uint64_t m;
    uint8_t s;

    if (dtype == HL_DT_FLOAT16)
    {
        // binary16: sign (1), exponent (5), mantissa (10)
        if (len != 2) goto errOut;
        lenM = 10;
        bias = 15;
        if (endian == HL_DT_ENDIAN_BIG)
        {
            e = (raw[0] & 0x7f) >> 2;
            m = (raw[0] & 0x03) << 7 | raw[1];
        }
        else
        {
            e = (raw[1] & 0x7f) >> 2;
            m = (raw[1] & 0x03) << 7 | raw[0];
        }
    }
    else if (dtype == HL_DT_FLOAT32)
    {
        // binary32: sign (1), exponent (8), mantissa (23)
        if (len != 4) goto errOut;
        lenM = 23;
        bias = 127;
        if (endian == HL_DT_ENDIAN_BIG)
        {
            e = (raw[0] & 0x7f) << 1 | (raw[1] & 0x80) >> 7;
            m = (raw[1] & 0x7f) << 16 | raw[2] << 8 | raw[3];
        }
        else
        {
            e = (raw[3] & 0x7f) << 1 | (raw[2] & 0x80) >> 7;
            m = (raw[2] & 0x7f) << 16 | raw[1] << 8 | raw[0];
        }
    }
    else if (dtype == HL_DT_FLOAT64)
    {
        // binary64: sign (1), exponent (11), mantissa (52)
        if (len != 8) goto errOut;
        lenM = 52;
        bias = 1023;
        if (endian == HL_DT_ENDIAN_BIG)
        {
            e = (raw[0] & 0x7f) << 4 | (raw[1] & 0xf0) >> 4;
            m = ((uint64_t) raw[1] & 0x0f) << 48 | (uint64_t) raw[2] << 40 |
                (uint64_t) raw[3] << 32 | raw[4] << 24 | raw[5] << 16 |
                raw[6] << 8 | raw[7];
        }
        else
        {
            e = (raw[7] & 0x7f) << 4 | (raw[6] & 0xf0) >> 4;
            m = ((uint64_t) raw[6] & 0x0f) << 48 | (uint64_t) raw[5] << 40 |
                (uint64_t) raw[4] << 32 | raw[3] << 24 | raw[2] << 16 |
                raw[1] << 8 | raw[0];
        }
    }
    else
    {
        goto errOut;
    }
    if (endian == HL_DT_ENDIAN_BIG)
    {
        s = raw[0] >> 7;
    }
    else
    {
        s = raw[len - 1] >> 7;
    }

    int64_t sign = s == 1 ? -1 : 1;
    e = e - bias;
    double md = m + (1llu << lenM);
    value = (md / (1llu << lenM)) * (1llu << e) * sign;
    snprintf(sBuf, sizeof(sBuf), "%f", value);
errOut:
    return sBuf;
}

char* convertInteger(const uint8_t* raw, unsigned int len, hldatatype dtype,
                     hlbyteorder endian)
{
    static char sBuf[40];
    char* formatStr;
    uint64_t value = 0;
    unsigned int byteLen = HL_DATATYPE_LEN[dtype];
    if (byteLen != len || dtype == HL_DT_NONE)
    {
        snprintf(sBuf, sizeof(sBuf), "?");
        return sBuf;
    }
    int byteNo;
    int byteInc;
    if (endian == HL_DT_ENDIAN_BIG)
    {
        byteNo = len - 1;
        byteInc = -1;
    }
    else if (endian == HL_DT_ENDIAN_LITTLE)
    {
        byteNo = 0;
        byteInc = 1;
    }
    for (unsigned int byteIdx = 0; byteIdx < len; ++byteIdx)
    {
        for (unsigned int bitNo = 0; bitNo < 8; ++bitNo)
        {
            uint64_t bitVal = raw[byteIdx] & (1 << bitNo);
            value = value + (bitVal << (byteNo * 8));
        }
        byteNo += byteInc;
    }
    if (dtype == HL_DT_INT8 || dtype == HL_DT_INT16 ||
        dtype == HL_DT_INT32 || dtype == HL_DT_INT64)
    {
        value = value - ((value & (1l << (len * 8 - 1))) << 1);
        formatStr = "%'lld";
    }
    else if (dtype == HL_DT_UINT8 || dtype == HL_DT_UINT16 ||
             dtype == HL_DT_UINT32 || dtype == HL_DT_UINT64)
    {
        formatStr = "%'llu";
    }
    snprintf(sBuf, sizeof(sBuf), formatStr, value);
    return sBuf;
}

char* bytesToString(const uint8_t* raw, unsigned int len, hldatatype dtype,
                    hlbyteorder endian)
{
    if (dtype == HL_DT_INT8 || dtype == HL_DT_INT16 ||
        dtype == HL_DT_INT32 || dtype == HL_DT_INT64 ||
        dtype == HL_DT_UINT8 || dtype == HL_DT_UINT16 ||
        dtype == HL_DT_UINT32 || dtype == HL_DT_UINT64)
    {
        return convertInteger(raw, len, dtype, endian);
    }
    else if (dtype == HL_DT_FLOAT16 || dtype == HL_DT_FLOAT32 ||
             dtype == HL_DT_FLOAT64)
    {
        return convertFloat(raw, len, dtype, endian);
    }
    else
    {
        return "?";
    }
}

void markers_win(tOutput* output, const tBuffer* hBuf)
{
    const tInt16 WIN_H = (LINES / 3 - 4) / 2 * 2;
    const tInt16 WIN_W = COLS - 10;
    const tInt16 WIN_POS_X = 5;
    const tInt16 WIN_POS_Y = LINES - (LINES / 3);

    int scrollOffset = 0;
    tInt16 ch=0;

    void drawWindow()
    {
        drawframe(output, WIN_POS_Y, WIN_POS_X, WIN_H + 1, WIN_W, "Marker");

        char posStr[4] = {0};
        if (hBuf->markerhlnum <= WIN_H / 2)
        {
            strncpy(posStr, "All", sizeof(posStr));
        }
        else if (scrollOffset == 0)
        {
            strncpy(posStr, "Top", sizeof(posStr));
        }
        else if (scrollOffset == hBuf->markerhlnum - (WIN_H / 2))
        {
            strncpy(posStr, "Bot", sizeof(posStr));
        }
        else
        {
            unsigned int p = (100 / hBuf->markerhlnum) * scrollOffset;
            snprintf(posStr, sizeof(posStr), "%02u%%", p);
        }
        setcolor(output, COLOR_BRACKETS);
        mvwprintw(output->win, WIN_POS_Y, WIN_POS_X + WIN_W - 6, "[%s]", posStr);

        for (int mIdx = scrollOffset;
             mIdx < hBuf->markerhlnum && 2 * (mIdx - scrollOffset) < WIN_H;
             ++mIdx)
        {
            tHighlight mCurr = hBuf->markerhl[mIdx];
            int posY = WIN_POS_Y + 2 * mIdx - scrollOffset * 2 + 1;
            // row 1
            setcolor(output, mCurr.color);
            mvwprintw(output->win, posY, WIN_POS_X + 2, "%*s", WIN_W - 4, "");
            wmove(output->win, posY, WIN_POS_X + 2);
            for (uint64_t i = mCurr.numA; i <= mCurr.numB; ++i)
            {
                wprintw(output->win, "%02x ", hBuf->data[i]);
            }
            mvwprintw(output->win, posY,
                      WIN_POS_X + WIN_W - strlen(mCurr.comment) - 2, mCurr.comment);
            setcolor(output, mCurr.colord);
            // row 2
            setcolor(output, COLOR_HEXFIELD);
            mvwprintw(output->win, posY + 1, WIN_POS_X + 2, "%s%-6s 0x%llx-0x%llx",
                    HL_BYTEORDER_STR[mCurr.endian], HL_DATATYPE_STR[mCurr.dtype],
                    mCurr.numA, mCurr.numB);
            char* valueStr = bytesToString(
                &hBuf->data[mCurr.numA], mCurr.numB - mCurr.numA + 1,
                mCurr.dtype, mCurr.endian);
            setcolor(output, COLOR_DIFF);
            mvwprintw(output->win, posY + 1,
                      WIN_POS_X + WIN_W - strlen(valueStr) - 2, valueStr);
        }
    }

    void doScroll(int nRows)
    {
        scrollOffset = scrollOffset + nRows;
        if (scrollOffset < 0)
        {
            scrollOffset = 0;
        }
        if (hBuf->markerhlnum <= (WIN_H / 2))
        {
            scrollOffset = 0;
        }
        else
        {
            if (scrollOffset > hBuf->markerhlnum - (WIN_H / 2))
            {
                scrollOffset = hBuf->markerhlnum - (WIN_H / 2);
            }
        }
        drawWindow();
    }

    setlocale(LC_NUMERIC, "");
    drawWindow();
    do
    {
        ch=getkey((tKeyTab*)output->pKeyTab,1);
        switch (ch)
        {
        case KEYUP:
            doScroll(-1);
            break;
        case KEYDOWN:
            doScroll(1);
            break;
        case KEYPGUP:
            doScroll(-10);
            break;
        case KEYPGDOWN:
            doScroll(10);
            break;
        }
    }
    while (ch != 'x' && ch != 'X' && ch != 'q' && ch != 'Q' && ch != KEYESC &&
           ch != KEYF10);
}
