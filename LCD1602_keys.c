/**********************************************************
   LCD1602 + 6 Keys : number setting  XXX.X
   Board : LY5A-L2A      Author: fang ze hao (2024010725)

   Display (row 0):  Set: XXX.X
        - 3 integer digits + 1 decimal digit
        - a blinking cursor marks the digit being edited
   Display (row 1):  shows "OK" after the confirm key

   Keys (independent, active-low):
     S1 P3.7  +     current digit +1   (wraps 9 -> 0)
     S2 P3.6  -     current digit -1   (wraps 0 -> 9)
     S3 P3.5  <-    move cursor left
     S4 P3.4  ->    move cursor right
     S5 P3.3  CLR   clear all (every digit -> 0)
     S6 P3.2  OK    confirm (show "OK" on row 1)

   NOTE 1 (keys): if a physical key does the wrong thing after
        flashing, you do NOT need to change the logic - just edit
        the P3^n number in the KEY_xx sbit lines below so each
        physical key points at the pin it is really wired to.

   NOTE 2 (LCD): the LCD data/control pins below are the common
        wiring (data on P0, RS/RW/EN on P2.0/P2.1/P2.2). If your
        board differs, change only the 4 LCD #define / sbit lines.
**********************************************************/
#include <reg52.h>

typedef unsigned char u8;
typedef unsigned int  u16;

/* ---------- LCD1602 pins (adjust to your board if needed) ---------- */
#define LCD_DATA  P0          /* 8-bit data bus            */
sbit LCD_RS = P2^0;           /* RS: 0=command 1=data      */
sbit LCD_RW = P2^1;           /* RW: 0=write (tie GND if unused) */
sbit LCD_EN = P2^2;           /* E : enable pulse          */

/* ---------- Key pins (active-low) ---------- */
sbit KEY_INC   = P3^7;        /* S1  +    */
sbit KEY_DEC   = P3^6;        /* S2  -    */
sbit KEY_LEFT  = P3^5;        /* S3  <-   */
sbit KEY_RIGHT = P3^4;        /* S4  ->   */
sbit KEY_CLR   = P3^3;        /* S5  CLR  */
sbit KEY_OK    = P3^2;        /* S6  OK   */

/* ---------- globals ---------- */
u8 digit[4] = {0, 0, 0, 0};   /* digit[0..2]=integer, digit[3]=decimal */
u8 cur = 0;                   /* current editing position 0..3         */

#define NUM_COL 5             /* row-0 column where the number starts   */

/* ---------- small blocking delay ---------- */
void Delay_ms(u16 ms)
{
    u16 i, j;
    for (i = 0; i < ms; i++)
        for (j = 0; j < 114; j++);
}

/* ---------- LCD low level ---------- */
void LCD_WriteCmd(u8 cmd)
{
    LCD_RS = 0;
    LCD_RW = 0;
    LCD_DATA = cmd;
    LCD_EN = 1;
    Delay_ms(1);
    LCD_EN = 0;
    Delay_ms(1);
}

void LCD_WriteData(u8 dat)
{
    LCD_RS = 1;
    LCD_RW = 0;
    LCD_DATA = dat;
    LCD_EN = 1;
    Delay_ms(1);
    LCD_EN = 0;
    Delay_ms(1);
}

void LCD_Init(void)
{
    Delay_ms(15);
    LCD_WriteCmd(0x38);   /* 8-bit bus, 2 lines, 5x7 dots         */
    LCD_WriteCmd(0x0F);   /* display ON, cursor ON, blink ON      */
    LCD_WriteCmd(0x06);   /* entry mode: address++, no shift      */
    LCD_WriteCmd(0x01);   /* clear screen                          */
    Delay_ms(2);
}

void LCD_SetCursor(u8 row, u8 col)
{
    LCD_WriteCmd((row == 0 ? 0x80 : 0xC0) + col);
}

void LCD_ShowString(u8 row, u8 col, u8 *s)
{
    LCD_SetCursor(row, col);
    while (*s) LCD_WriteData(*s++);
}

/* ---------- show the XXX.X number on row 0 ---------- */
void ShowNumber(void)
{
    LCD_SetCursor(0, NUM_COL);
    LCD_WriteData('0' + digit[0]);
    LCD_WriteData('0' + digit[1]);
    LCD_WriteData('0' + digit[2]);
    LCD_WriteData('.');
    LCD_WriteData('0' + digit[3]);
}

/* place the blinking cursor on the current digit (skip the '.') */
void UpdateCursor(void)
{
    u8 col = NUM_COL + (cur < 3 ? cur : cur + 1);
    LCD_SetCursor(0, col);
}

/* wipe the status area on row 1 */
void ClearStatus(void)
{
    LCD_ShowString(1, 0, "    ");
}

/* ---------- key scan: returns 1..6, or 0 if none (with debounce) ---------- */
u8 ScanKeys(void)
{
    u8 k = 0;
    if      (KEY_INC   == 0) k = 1;
    else if (KEY_DEC   == 0) k = 2;
    else if (KEY_LEFT  == 0) k = 3;
    else if (KEY_RIGHT == 0) k = 4;
    else if (KEY_CLR   == 0) k = 5;
    else if (KEY_OK    == 0) k = 6;

    if (k) {
        Delay_ms(15);                 /* debounce, then re-check same key */
        switch (k) {
            case 1: if (KEY_INC)   k = 0; break;
            case 2: if (KEY_DEC)   k = 0; break;
            case 3: if (KEY_LEFT)  k = 0; break;
            case 4: if (KEY_RIGHT) k = 0; break;
            case 5: if (KEY_CLR)   k = 0; break;
            case 6: if (KEY_OK)    k = 0; break;
        }
    }
    return k;
}

/* wait until the pressed key is released (one action per press) */
void WaitRelease(u8 k)
{
    switch (k) {
        case 1: while (!KEY_INC)   ; break;
        case 2: while (!KEY_DEC)   ; break;
        case 3: while (!KEY_LEFT)  ; break;
        case 4: while (!KEY_RIGHT) ; break;
        case 5: while (!KEY_CLR)   ; break;
        case 6: while (!KEY_OK)    ; break;
    }
    Delay_ms(5);
}

/* ---------- main ---------- */
void main(void)
{
    u8 key;

    LCD_Init();
    LCD_ShowString(0, 0, "Set:");
    ShowNumber();
    UpdateCursor();

    while (1) {
        key = ScanKeys();
        if (key) {
            switch (key) {
                case 1:                                  /* S1  +1 */
                    digit[cur] = (digit[cur] + 1) % 10;
                    ClearStatus();
                    break;
                case 2:                                  /* S2  -1 */
                    digit[cur] = (digit[cur] + 9) % 10;
                    ClearStatus();
                    break;
                case 3:                                  /* S3  left */
                    cur = (cur == 0) ? 3 : cur - 1;
                    break;
                case 4:                                  /* S4  right */
                    cur = (cur == 3) ? 0 : cur + 1;
                    break;
                case 5:                                  /* S5  clear */
                    digit[0] = digit[1] = digit[2] = digit[3] = 0;
                    cur = 0;
                    ClearStatus();
                    break;
                case 6:                                  /* S6  OK */
                    LCD_ShowString(1, 0, "OK");
                    break;
            }
            ShowNumber();
            UpdateCursor();
            WaitRelease(key);
        }
    }
}
