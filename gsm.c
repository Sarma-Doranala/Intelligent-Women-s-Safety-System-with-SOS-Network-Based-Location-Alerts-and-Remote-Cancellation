//gsm.c  -  SIMCom A7670C AT command layer (UART0)

#include <string.h>
#include "types.h"
#include "delay.h"
#include "uart.h"
#include "gsm.h"

#define GSM_RX_SIZE    320

static s8  gsm_rx[GSM_RX_SIZE];       /* text received since the last command */
static u32 gsm_len = 0;
static u32 gsm_ready = 0;
static u32 gsm_new_sms = 0;           /* index from the last +CMTI, 0 = none  */

/* ---------------------------------------------------------------- */
/* helpers                                                          */
/* ---------------------------------------------------------------- */

static void GSM_ClearRx(void)
{
    gsm_len = 0;
    gsm_rx[0] = '\0';
}

/* move everything the UART ISR has stored into gsm_rx */
static void GSM_Collect(void)
{
    s32 c;
    u32 half = GSM_RX_SIZE / 2;

    while((c = UART0_RxGet()) >= 0)
    {
        if(gsm_len >= (GSM_RX_SIZE - 1))
        {
            /* full: drop the oldest half */
            memmove(gsm_rx, gsm_rx + half, gsm_len - half);
            gsm_len -= half;
        }
        gsm_rx[gsm_len++] = (s8)c;
        gsm_rx[gsm_len] = '\0';
    }
}

/* look for  +CMTI: "SM",<index>  and remember the index */
static void GSM_ScanURC(void)
{
    s8 *p;
    s8 *c;
    u32 n;

    p = strstr(gsm_rx, "+CMTI:");
    if(p == 0)
        return;

    c = strchr(p, ',');
    if(c == 0)
        return;
    c++;

    n = 0;
    while(*c >= '0' && *c <= '9')
    {
        n = (n * 10) + (*c - '0');
        c++;
    }

    /* line must be complete, otherwise wait for the rest */
    if(*c != '\r' && *c != '\n')
        return;

    if(n > 0)
        gsm_new_sms = n;

    *p = ' ';                          /* so it is not reported again */
}

/* wait until 'expect' arrives, an ERROR arrives or the time is over */
static u32 GSM_WaitFor(s8 *expect, u32 timeout_ms)
{
    u32 t = 0;
    u32 found = 0;

    while(1)
    {
        GSM_Collect();

        if(strstr(gsm_rx, expect))
        {
            found = 1;
            break;
        }
        if(strstr(gsm_rx, "ERROR"))
            break;
        if(t >= timeout_ms)
            break;

        delay_ms(1);
        t++;
    }

    GSM_ScanURC();
    return found;
}

static u32 GSM_SendCmd(s8 *cmd, s8 *expect, u32 timeout_ms)
{
    GSM_Poll();                        /* drain old data, remember URCs */
    GSM_ClearRx();

    U0_TxStr(cmd);
    UART0_Tx('\r');

    return GSM_WaitFor(expect, timeout_ms);
}

/* append decimal number to a string */
static void GSM_AppendU32(s8 *dst, u32 n)
{
    s8 tmp[10];
    s32 i = 0;

    while(*dst)
        dst++;

    if(n == 0)
        tmp[i++] = '0';

    while(n > 0)
    {
        tmp[i++] = (s8)((n % 10) + '0');
        n /= 10;
    }
    while(i > 0)
        *dst++ = tmp[--i];

    *dst = '\0';
}

/* "+CEREG: 0,1"  or  "+CREG: 0,5"  -> registered */
static u32 GSM_RegisteredIn(s8 *tag)
{
    s8 *p;

    p = strstr(gsm_rx, tag);
    if(p == 0)
        return 0;

    p = strchr(p, ',');
    if(p == 0)
        return 0;
    p++;

    return (*p == '1' || *p == '5');
}

/* ---------------------------------------------------------------- */
/* public functions                                                 */
/* ---------------------------------------------------------------- */

void GSM_Poll(void)
{
    GSM_Collect();
    GSM_ScanURC();

    /* nothing half received that we still need -> start clean */
    if(strstr(gsm_rx, "+CMTI:") == 0)
        GSM_ClearRx();
}

u32 GSM_IsReady(void)
{
    return gsm_ready;
}

u32 GSM_Init(void)
{
    u32 bauds[2];
    u32 b;
    u32 tries;
    u32 found = 0;

    bauds[0] = 115200;                 /* A7670C factory default          */
    bauds[1] = 9600;

    gsm_ready = 0;

    for(b = 0; b < 2 && !found; b++)
    {
        UART0_SetBaud(bauds[b]);
        UART0_RxFlush();

        for(tries = 0; tries < 3; tries++)
        {
            if(GSM_SendCmd("AT", "OK", 500))
            {
                found = 1;
                break;
            }
        }
    }

    if(!found)
        return 0;

    GSM_SendCmd("ATE0", "OK", 1000);                         /* echo off            */

    if(!GSM_SendCmd("AT+CMGF=1", "OK", 1000))                /* SMS text mode       */
        return 0;

    GSM_SendCmd("AT+CPMS=\"SM\",\"SM\",\"SM\"", "OK", 3000); /* SMS stored on SIM   */
    GSM_SendCmd("AT+CNMI=2,1,0,0,0", "OK", 1000);            /* +CMTI on new SMS    */
    GSM_SendCmd("AT+CMGD=1,4", "OK", 5000);                  /* delete old SMS      */

    gsm_ready = 1;
    return 1;
}

u32 GSM_CheckNetwork(u32 timeout_s)
{
    u32 t;

    for(t = 0; t < timeout_s; t++)
    {
        if(GSM_SendCmd("AT+CEREG?", "OK", 1000) && GSM_RegisteredIn("+CEREG:"))
            return 1;

        if(GSM_SendCmd("AT+CREG?", "OK", 1000) && GSM_RegisteredIn("+CREG:"))
            return 1;

        delay_ms(1000);
    }
    return 0;
}

u32 GSM_SendSMS(u8 *number, s8 *text)
{
    u32 ok;

    GSM_Poll();
    GSM_ClearRx();

    U0_TxStr("AT+CMGS=\"" GSM_COUNTRY_CODE);
    U0_TxStr((s8 *)number);
    U0_TxStr("\"\r");

    if(!GSM_WaitFor(">", 5000))
    {
        UART0_Tx(0x1B);                /* ESC : cancel */
        GSM_WaitFor("OK", 1000);
        return 0;
    }

    GSM_ClearRx();

    U0_TxStr(text);
    UART0_Tx(0x1A);                    /* Ctrl-Z : send */

    ok = GSM_WaitFor("+CMGS:", 30000);
    GSM_WaitFor("OK", 2000);           /* swallow the final OK */

    return ok;
}

void GSM_HangUp(void)
{
    GSM_SendCmd("ATH", "OK", 2000);
}

u32 GSM_Call(u8 *number, u32 ring_ms)
{
    u32 t = 0;
    u32 answered = 0;
    u32 ended = 0;

    GSM_Poll();
    GSM_ClearRx();

    U0_TxStr("ATD" GSM_COUNTRY_CODE);
    U0_TxStr((s8 *)number);
    U0_TxStr(";\r");

    /* ring phase */
    while(t < ring_ms)
    {
        GSM_Collect();

        if(strstr(gsm_rx, "VOICE CALL: BEGIN"))
        {
            answered = 1;
            break;
        }
        if(strstr(gsm_rx, "NO CARRIER") || strstr(gsm_rx, "BUSY") ||
           strstr(gsm_rx, "NO ANSWER")  || strstr(gsm_rx, "VOICE CALL: END") ||
           strstr(gsm_rx, "ERROR"))
        {
            ended = 1;
            break;
        }
        delay_ms(1);
        t++;
    }

    /* answered: keep the line for a while, stop early if the other side hangs up */
    if(answered)
    {
        t = 0;
        while(t < GSM_ANSWERED_HOLD_MS)
        {
            GSM_Collect();
            if(strstr(gsm_rx, "NO CARRIER") || strstr(gsm_rx, "VOICE CALL: END"))
            {
                ended = 1;
                break;
            }
            delay_ms(1);
            t++;
        }
    }

    GSM_ScanURC();

    if(!ended)
        GSM_HangUp();

    return answered;
}

u32 GSM_GetNewSMSIndex(void)
{
    u32 idx = gsm_new_sms;

    gsm_new_sms = 0;
    return idx;
}

/* Text mode reply looks like:
   +CMGR: "REC UNREAD","+919876543210","","26/12/14,12:45:00+22"<CR><LF>
   STOP 482731<CR><LF><CR><LF>OK
*/
u32 GSM_ReadSMS(u32 index, s8 *sender, u32 sender_size, s8 *body, u32 body_size)
{
    s8 cmd[24];
    s8 *p;
    s8 *q;
    s8 *r;
    u32 n;

    strcpy(cmd, "AT+CMGR=");
    GSM_AppendU32(cmd, index);

    sender[0] = '\0';
    body[0] = '\0';

    if(!GSM_SendCmd(cmd, "OK", 3000))
        return 0;

    p = strstr(gsm_rx, "+CMGR:");
    if(p == 0)
        return 0;

    q = strchr(p, '"');                /* opening quote of status      */
    if(q == 0) return 0;
    q = strchr(q + 1, '"');            /* closing quote of status      */
    if(q == 0) return 0;
    q = strchr(q + 1, '"');            /* opening quote of sender      */
    if(q == 0) return 0;
    r = strchr(q + 1, '"');            /* closing quote of sender      */
    if(r == 0) return 0;

    n = 0;
    q++;
    while(q < r && n < (sender_size - 1))
        sender[n++] = *q++;
    sender[n] = '\0';

    q = strchr(r, '\n');               /* end of header line           */
    if(q == 0) return 0;
    q++;

    n = 0;
    while(*q != '\0' && *q != '\r' && *q != '\n' && n < (body_size - 1))
        body[n++] = *q++;
    body[n] = '\0';

    return 1;
}

void GSM_DeleteSMS(u32 index)
{
    s8 cmd[24];

    strcpy(cmd, "AT+CMGD=");
    GSM_AppendU32(cmd, index);

    GSM_SendCmd(cmd, "OK", 3000);
}

/* AT+CLBS=1 -> OK, then  +CLBS: <ret_code>,<latitude>,<longitude>,<acc> */
u32 GSM_GetLocation(s8 *lat, u32 lat_size, s8 *lon, u32 lon_size)
{
    s8 *p;
    u32 n;

    lat[0] = '\0';
    lon[0] = '\0';

    GSM_Poll();
    GSM_ClearRx();
    U0_TxStr("AT+CLBS=1\r");

    if(!GSM_WaitFor("+CLBS:", 20000))
        return 0;

    delay_ms(300);                       /* let the rest of the line arrive */
    GSM_Collect();

    p = strstr(gsm_rx, "+CLBS:");
    if(p == 0)
        return 0;
    p += 6;
    while(*p == ' ')
        p++;

    if(p[0] != '0' || p[1] != ',')       /* ret_code 0 = success */
        return 0;
    p += 2;

    n = 0;
    while(*p && *p != ',' && n < (lat_size - 1))
        lat[n++] = *p++;
    lat[n] = '\0';
    if(*p != ',')
        return 0;
    p++;

    n = 0;
    while(*p && *p != ',' && *p != '\r' && *p != '\n' && n < (lon_size - 1))
        lon[n++] = *p++;
    lon[n] = '\0';

    return (lat[0] != '\0' && lon[0] != '\0');
}
