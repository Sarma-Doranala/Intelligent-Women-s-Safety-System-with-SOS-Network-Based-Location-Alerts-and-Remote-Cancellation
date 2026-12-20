//sos.c  -  SOS session: SMS + call, periodic updates, STOP / STATUS by SMS, local cancel

#include <LPC21xx.h>
#include <string.h>
#include "types.h"
#include "defines.h"
#include "LCD.h"
#include "delay.h"
#include "gsm.h"
#include "eint.h"
#include "menu.h"
#include "number_menu.h"
#include "settings.h"
#include "sos.h"

#define SOS_SW2_PIN            7        /* P0.7 = EINT2 */
#define STATUS_MIN_GAP_S       10       /* rate limit for STATUS replies */

#define CMD_NONE               0
#define CMD_STOP               1
#define CMD_STATUS             2

static u32 sos_active = 0;
static u32 sos_token = 0;               /* 6 digit session code, 0 = never used  */
static u32 sos_update_no = 0;
static u32 sos_last_tick = 0;           /* seconds-of-day of last SMS round      */
static u32 sos_interval = SETTINGS_INTERVAL_DEFAULT_S;   /* seconds between update SMS (EEPROM) */
static u32 sos_initial_pending = 0;
static u32 sos_retry = 0;
static u32 sos_sent_primary = 0;
static u32 sos_sent_secondary = 0;
static u32 sos_call_done = 0;
static u32 sos_shown_second = 60;
static u32 sos_status_tick = 0;
static u32 sos_status_valid = 0;

static u8  sos_primary[11];
static u8  sos_secondary[11];
static u32 sos_has_primary = 0;
static u32 sos_has_secondary = 0;

static s8  sos_lat[16];
static s8  sos_lon[16];
static u32 sos_loc_valid = 0;     /* we have some position            */
static u32 sos_loc_fresh = 0;     /* this one came from the last try  */

/* ---------------------------------------------------------------- */
/* small helpers (no sprintf, keeps the code small)                 */
/* ---------------------------------------------------------------- */

static u32 SOS_SecondsOfDay(void)
{
    return (HOUR * 3600) + (MIN * 60) + SEC;
}

static u32 SOS_Elapsed(u32 since)
{
    u32 now = SOS_SecondsOfDay();

    if(now >= since)
        return now - since;

    return (now + 86400) - since;       /* midnight rollover */
}

static s8 *AppendStr(s8 *d, s8 *s)
{
    while(*s)
        *d++ = *s++;
    *d = '\0';
    return d;
}

static s8 *AppendU32(s8 *d, u32 n)
{
    s8 tmp[10];
    s32 i = 0;

    if(n == 0)
        tmp[i++] = '0';

    while(n > 0)
    {
        tmp[i++] = (s8)((n % 10) + '0');
        n /= 10;
    }
    while(i > 0)
        *d++ = tmp[--i];

    *d = '\0';
    return d;
}

static s8 *Append2(s8 *d, u32 n)
{
    *d++ = (s8)(((n / 10) % 10) + '0');
    *d++ = (s8)((n % 10) + '0');
    *d = '\0';
    return d;
}

static s8 *AppendTime(s8 *d)
{
    d = Append2(d, HOUR);   d = AppendStr(d, ":");
    d = Append2(d, MIN);    d = AppendStr(d, ":");
    d = Append2(d, SEC);
    return d;
}

static s8 *AppendDate(s8 *d)
{
    d = Append2(d, DOM);    d = AppendStr(d, "/");
    d = Append2(d, MONTH);  d = AppendStr(d, "/");
    d = AppendU32(d, YEAR);
    return d;
}

static u32 StartsWithNoCase(s8 *s, s8 *word)
{
    while(*word)
    {
        s8 c = *s;

        if(c >= 'a' && c <= 'z')
            c = (s8)(c - 'a' + 'A');

        if(c != *word)
            return 0;

        s++;
        word++;
    }
    return 1;
}

/* Timer0 free running: its value at the moment of the key press seeds the token */
void SOS_Init(void)
{
    T0TCR = 0x02;                       /* reset */
    T0PR  = 0;
    T0TCR = 0x01;                       /* run   */

    sos_active = 0;
}

static u32 SOS_NewToken(void)
{
    u32 seed;

    seed  = T0TC ^ (SOS_SecondsOfDay() * 2654435761u);
    seed  = (seed * 1664525u) + 1013904223u;
    seed ^= (seed >> 16);

    return (seed % 900000u) + 100000u;  /* 100000 .. 999999 */
}

static void SOS_LoadContacts(void)
{
    sos_has_primary   = GetPrimaryNumber(sos_primary);
    sos_has_secondary = GetSecondaryNumber(sos_secondary);
}

/* ---------------------------------------------------------------- */
/* messages                                                         */
/* ---------------------------------------------------------------- */

/* kind: "SOS ALERT" or "SOS UPDATE #n" is built by the caller */

/*static void SOS_BuildMessage(s8 *msg, u32 update)
{
    s8 *d;

    if(update == 0)
    {
        d = AppendStr(msg, "SOS ALERT! HELP NEEDED.");
    }
    else
    {
        d = AppendStr(msg, "SOS UPDATE #");
        d = AppendU32(d, update);
        d = AppendStr(d, ".");
    }

    d = AppendStr(d, " ID:");
    d = AppendU32(d, sos_token);
    d = AppendStr(d, " TIME:");
    d = AppendTime(d);
    d = AppendStr(d, " ");
    d = AppendDate(d);
    d = AppendStr(d, " LOCATION: UNAVAILABLE. REPLY STOP ");
    d = AppendU32(d, sos_token);
    AppendStr(d, " TO STOP.");
}*/

static void SOS_BuildMessage(s8 *msg, u32 update)
{
    s8 *d;

    if(update == 0)
    {
        d = AppendStr(msg, "SOS ALERT! HELP NEEDED.");
    }
    else
    {
        d = AppendStr(msg, "SOS UPDATE #");
        d = AppendU32(d, update);
        d = AppendStr(d, ".");
    }

    d = AppendStr(d, " ID:");
    d = AppendU32(d, sos_token);
    d = AppendStr(d, " TIME:");
    d = AppendTime(d);
    d = AppendStr(d, " ");
    d = AppendDate(d);

    if(sos_loc_valid)
    {
        d = AppendStr(d, " LOC: https://maps.google.com/?q=");
        d = AppendStr(d, sos_lat);
        d = AppendStr(d, ",");
        d = AppendStr(d, sos_lon);
        if(!sos_loc_fresh)
            d = AppendStr(d, " (LAST KNOWN)");
    }
    else
    {
        d = AppendStr(d, " LOCATION: UNAVAILABLE");
    }

    d = AppendStr(d, ". REPLY STOP ");
    d = AppendU32(d, sos_token);
    AppendStr(d, " TO STOP.");
}

/* Contact policy: PRIMARY FIRST.
   The text goes to the primary number. Only when there is no primary number or
   the SMS to the primary FAILED (modem did not confirm +CMGS) it is sent to the
   secondary number. Returns 1 if somebody received it. */
static u32 SOS_SendToContacts(s8 *msg)
{
    if(sos_has_primary && GSM_SendSMS(sos_primary, msg))
        return 1;

    if(sos_has_secondary && GSM_SendSMS(sos_secondary, msg))
        return 1;

    return 0;
}

/* ---------------------------------------------------------------- */
/* LCD                                                              */
/* ---------------------------------------------------------------- */

static void SOS_Show(s8 *line1, s8 *line2)
{
    WRITE_LCD_CMD(0x01);
    StrLCD((u8 *)line1);
    WRITE_LCD_CMD(0xC0);
    StrLCD((u8 *)line2);
}

static void SOS_RefreshDisplay(void)
{
    u32 s = SEC;

    if(s == sos_shown_second)
        return;

    sos_shown_second = s;

    WRITE_LCD_CMD(0x80);
    StrLCD("SOS ACTIVE      ");

    WRITE_LCD_CMD(0xC0);
    WRITE_LCD_DATA((HOUR / 10) + '0');
    WRITE_LCD_DATA((HOUR % 10) + '0');
    WRITE_LCD_DATA(':');
    WRITE_LCD_DATA((MIN / 10) + '0');
    WRITE_LCD_DATA((MIN % 10) + '0');
    WRITE_LCD_DATA(':');
    WRITE_LCD_DATA((SEC / 10) + '0');
    WRITE_LCD_DATA((SEC % 10) + '0');
    StrLCD("  UPD:");
    WRITE_LCD_DATA(((sos_update_no / 10) % 10) + '0');
    WRITE_LCD_DATA((sos_update_no % 10) + '0');
}

/* ---------------------------------------------------------------- */
/* session control                                                  */
/* ---------------------------------------------------------------- */

u32 SOS_IsActive(void)
{
    return sos_active;
}

void SOS_Start(void)
{
    if(sos_active)
        return;

    SOS_LoadContacts();

    if(!sos_has_primary && !sos_has_secondary)
    {
        SOS_Show("NO NUMBER SET", "USE SW1 MENU");
        delay_ms(2000);
        return;
    }

    sos_interval        = Settings_GetInterval();   /* EEPROM value, 3.MSG GAP in the menu */
    sos_token           = SOS_NewToken();
    sos_update_no       = 0;
    sos_retry           = 0;
    sos_sent_primary    = 0;
    sos_sent_secondary  = 0;
    sos_call_done       = 0;
    sos_initial_pending = 1;
    sos_shown_second    = 60;
    sos_last_tick       = SOS_SecondsOfDay();
    sos_active          = 1;
		sos_loc_valid = 0;              /* never reuse a position from an old SOS */

    SOS_Show("SOS ACTIVATED", "PLEASE WAIT...");
}

static void SOS_Stop(s8 *line2)
{
    sos_active = 0;
    SOS_Show("SOS STOPPED", line2);
    delay_ms(1500);
}

/* first alert: SMS to every contact, then ONE attention call */

static void SOS_RefreshLocation(void)
{
    s8 la[16];
    s8 lo[16];

    if(GSM_GetLocation(la, sizeof(la), lo, sizeof(lo)))
    {
        strcpy(sos_lat, la);
        strcpy(sos_lon, lo);
        sos_loc_valid = 1;
        sos_loc_fresh = 1;
    }
    else
    {
        sos_loc_fresh = 0;          /* keep the last known position, if any */
    }
}

static void SOS_SendInitial(void)
{
    s8  msg[161];
    u32 answered = 0;
    u32 all_sent;

    sos_retry++;

    if(!GSM_IsReady())
    {
        SOS_Show("SOS ACTIVE", "GSM INIT...");
        if(!GSM_Init())
        {
            SOS_Show("GSM ERROR", "RETRYING...");
            delay_ms(2000);
            goto finish;
        }
    }

    SOS_Show("SOS ACTIVE", "NETWORK CHECK");
    if(!GSM_CheckNetwork(10))
    {
        SOS_Show("NO NETWORK", "RETRYING...");
        delay_ms(2000);
        goto finish;
    }
		SOS_RefreshLocation();
    SOS_BuildMessage(msg, 0);

    if(sos_has_primary && !sos_sent_primary)
    {
        SOS_Show("SOS ACTIVE", "SMS PRIMARY...");
        sos_sent_primary = GSM_SendSMS(sos_primary, msg);
    }

    /* secondary ONLY when there is no primary number, or the primary SMS failed */
    if(!sos_sent_primary && sos_has_secondary && !sos_sent_secondary)
    {
        if(sos_has_primary)
            SOS_Show("PRIMARY FAILED", "SMS SECONDARY..");
        else
            SOS_Show("SOS ACTIVE", "SMS SECONDARY..");

        sos_sent_secondary = GSM_SendSMS(sos_secondary, msg);
    }

    if(!sos_call_done)
    {
        sos_call_done = 1;

        if(sos_has_primary)
        {
            SOS_Show("SOS ACTIVE", "CALL PRIMARY...");
            answered = GSM_Call(sos_primary, SOS_CALL_RING_MS);
        }

        if(!answered && sos_has_secondary)
        {
            SOS_Show("SOS ACTIVE", "CALL SECONDARY.");
            GSM_Call(sos_secondary, SOS_CALL_RING_MS);
        }
    }

finish:
    /* done = the primary got it (or, with no primary number, the secondary did).
       If only the secondary got it, the primary is still retried until the tries run out. */
    all_sent = sos_has_primary ? sos_sent_primary : sos_sent_secondary;

    if(all_sent || sos_retry >= SOS_MAX_INITIAL_TRIES)
        sos_initial_pending = 0;

    sos_last_tick = SOS_SecondsOfDay();
    sos_shown_second = 60;
    WRITE_LCD_CMD(0x01);
}

/*static void SOS_SendUpdate(void)
{
    s8 msg[161];

    sos_update_no++;
    SOS_BuildMessage(msg, sos_update_no);

    if(!GSM_IsReady())
        GSM_Init();

    SOS_SendToContacts(msg);

    sos_last_tick = SOS_SecondsOfDay();
}*/

static void SOS_SendUpdate(void)
{
    s8 msg[161];

    if(!GSM_IsReady())
        GSM_Init();

    sos_update_no++;
    SOS_RefreshLocation();
    SOS_BuildMessage(msg, sos_update_no);

    SOS_SendToContacts(msg);

    sos_last_tick = SOS_SecondsOfDay();
}
/* ---------------------------------------------------------------- */
/* incoming SMS: STOP <code> / STATUS <code>                        */
/* ---------------------------------------------------------------- */

/* sender must end with one of the stored 10 digit numbers.
   returns pointer to that number, or 0 if the sender is unknown */
static u8 *SOS_FindContact(s8 *sender)
{
    u32 len = strlen(sender);
    s8 *tail;

    if(len < 10)
        return 0;

    tail = sender + (len - 10);

    if(sos_has_primary && strncmp(tail, (s8 *)sos_primary, 10) == 0)
        return sos_primary;

    if(sos_has_secondary && strncmp(tail, (s8 *)sos_secondary, 10) == 0)
        return sos_secondary;

    return 0;
}

static void SOS_ParseCommand(s8 *body, u32 *cmd, u32 *code)
{
    s8 *p = body;

    *cmd  = CMD_NONE;
    *code = 0;

    while(*p == ' ')
        p++;

    if(StartsWithNoCase(p, "STOP"))
    {
        *cmd = CMD_STOP;
        p += 4;
    }
    else if(StartsWithNoCase(p, "STATUS"))
    {
        *cmd = CMD_STATUS;
        p += 6;
    }
    else
        return;

    while(*p == ' ')
        p++;

    while(*p >= '0' && *p <= '9')
    {
        *code = (*code * 10) + (*p - '0');
        p++;
    }
}

/* " LOC: https://maps.google.com/?q=<lat>,<lon>" (or LOCATION: UNAVAILABLE),
   same wording as SOS_BuildMessage(). Returns the new end of the string. */
static s8 *SOS_AppendLocation(s8 *d)
{
    if(sos_loc_valid)
    {
        d = AppendStr(d, " LOC: https://maps.google.com/?q=");
        d = AppendStr(d, sos_lat);
        d = AppendStr(d, ",");
        d = AppendStr(d, sos_lon);
        if(!sos_loc_fresh)
            d = AppendStr(d, " (LAST KNOWN)");
    }
    else
    {
        d = AppendStr(d, " LOCATION: UNAVAILABLE");
    }
    return d;
}

static void SOS_ProcessIncoming(void)
{
    s8  sender[24];
    s8  body[48];
    s8  reply[161];
    s8 *d;
    u8 *contact;
    u32 idx;
    u32 cmd;
    u32 code;

    GSM_Poll();

    idx = GSM_GetNewSMSIndex();
    if(idx == 0)
        return;

    if(!GSM_ReadSMS(idx, sender, sizeof(sender), body, sizeof(body)))
    {
        GSM_DeleteSMS(idx);
        return;
    }
    GSM_DeleteSMS(idx);

    SOS_LoadContacts();

    contact = SOS_FindContact(sender);
    if(contact == 0)
        return;                         /* unknown number: ignore, SOS continues */

    SOS_ParseCommand(body, &cmd, &code);

    if(cmd == CMD_NONE)
        return;

    if(sos_token == 0 || code != sos_token)
        return;                         /* missing / wrong code: ignore */

    if(cmd == CMD_STOP)
    {
        if(sos_active)
        {
            d = AppendStr(reply, "SOS STOPPED. ID:");
            AppendU32(d, sos_token);
            SOS_Stop("BY SMS");
        }
        else
        {
            AppendStr(reply, "SOS ALREADY STOPPED.");   /* idempotent */
        }
        GSM_SendSMS(contact, reply);
    }
    else if(cmd == CMD_STATUS)
    {
        if(sos_status_valid && SOS_Elapsed(sos_status_tick) < STATUS_MIN_GAP_S)
            return;                     /* rate limit */

        sos_status_valid = 1;
        sos_status_tick  = SOS_SecondsOfDay();

        if(sos_active)
        {
            SOS_RefreshLocation();          /* newest position for the reply */

            d = AppendStr(reply, "SOS ACTIVE. UPDATES SENT:");
            d = AppendU32(d, sos_update_no);
            d = AppendStr(d, ". TIME:");
            d = AppendTime(d);
            d = AppendStr(d, ".");
            SOS_AppendLocation(d);
        }
        else
        {
            AppendStr(reply, "SOS NOT ACTIVE.");
        }
        GSM_SendSMS(contact, reply);
    }
}

/* ---------------------------------------------------------------- */
/* local cancel: hold SW2 for 5 s, then admin PIN                   */
/* ---------------------------------------------------------------- */

static void SOS_CheckLocalCancel(void)
{
    u32 held = 0;
    s8  msg[80];
    s8 *d;

    if(sos_flag == 0)
        return;

    delay_ms(30);                                   /* debounce */

    if(READBIT(IOPIN0, SOS_SW2_PIN) != 0)           /* only a bounce */
    {
        sos_flag = 0;
        EXTINT = (1 << 2);
        return;
    }

    SOS_Show("HOLD 5 SEC TO", "CANCEL SOS");

    while(READBIT(IOPIN0, SOS_SW2_PIN) == 0 && held < SOS_CANCEL_HOLD_MS)
    {
        delay_ms(10);
        held += 10;
    }

    if(held >= SOS_CANCEL_HOLD_MS)
    {
        held = 0;
        while(READBIT(IOPIN0, SOS_SW2_PIN) == 0 && held < 5000)   /* wait for release */
        {
            delay_ms(10);
            held += 10;
        }
        delay_ms(30);

        if(CheckPIN())
        {
            d = AppendStr(msg, "SOS CANCELLED BY USER. ID:");
            AppendU32(d, sos_token);

            SOS_Show("SOS CANCELLED", "SENDING SMS...");
            SOS_SendToContacts(msg);
            SOS_Stop("BY USER");
        }
        else
        {
            SOS_Show("CANCEL FAILED", "SOS CONTINUES");
            delay_ms(1500);
        }
    }

    sos_shown_second = 60;
    WRITE_LCD_CMD(0x01);

    sos_flag = 0;
    EXTINT = (1 << 2);
}

/* ---------------------------------------------------------------- */
/* main loop hook                                                   */
/* ---------------------------------------------------------------- */

void SOS_Task(void)
{
    if(!sos_active)
    {
        /* still answer STOP / STATUS after the session (idempotent) */
        if(GSM_IsReady())
            SOS_ProcessIncoming();
        return;
    }

    SOS_CheckLocalCancel();
    if(!sos_active)
        return;

    SOS_ProcessIncoming();
    if(!sos_active)
        return;

    if(sos_initial_pending)
    {
        SOS_SendInitial();
        return;
    }

    if(SOS_Elapsed(sos_last_tick) >= sos_interval)
        SOS_SendUpdate();

    SOS_RefreshDisplay();
}
