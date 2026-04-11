#include <string.h>
#include <locale.h>
#include "markers_win.h"
#include "output.h"
#include "input.h"

static const char* HL_DATATYPE_STR[] = {"none", "int8", "int16", "int32", "int64",
                                        "uint8", "uint16", "uint32", "uint64"};
static const char* HL_BYTEORDER_STR[] = {" ", "<", ">"};
static const unsigned int HL_DATATYPE_LEN[] = {0, 1, 2, 4, 8, 1, 2, 4, 8};

char* bytesToString(const uint8_t* raw, unsigned int len, hldatatype dtype,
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
