/* dlg_simple.c
 * 담당: 장태현
 * 설명: 간단한 대화상자 - 숫자 한 개 입력(수량 변경), 글 보기(폐기 통계)
 */
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "dlg_simple.h"
#include "gui_dialog.h"
/* ---------------------------------------------------------------- 숫자 한 개 입력 창 (수량 변경) */

typedef struct { DlgBase b; const wchar_t *label; int initial, min, max; int value; int ok; } NumDlg;

static void numCreate(HWND h, DlgBase *base)
{
    NumDlg *d = (NumDlg *)base;
    HWND e;

    mk(h, L"STATIC", d->label, SS_LEFT, 0, 16, 16, 308, 44);
    e = mk(h, L"EDIT", L"", ES_AUTOHSCROLL | ES_NUMBER | WS_TABSTOP, ID_PROMPT, 16, 64, 120, 26);
    mk(h, L"BUTTON", L"확인", BS_DEFPUSHBUTTON | WS_TABSTOP, IDOK, 148, 104, 88, 30);
    mk(h, L"BUTTON", L"취소", BS_PUSHBUTTON | WS_TABSTOP, IDCANCEL, 244, 104, 80, 30);
    SetDlgItemInt(h, ID_PROMPT, d->initial, FALSE);
    SendMessageW(e, EM_SETSEL, 0, -1);
    SetFocus(e);
}

static void numCommand(HWND h, DlgBase *base, int id, int code)
{
    NumDlg *d = (NumDlg *)base;
    (void)code;

    if (id == IDCANCEL) { d->b.done = 1; return; }
    if (id == IDOK) {
        BOOL okNum = FALSE;
        UINT v = GetDlgItemInt(h, ID_PROMPT, &okNum, FALSE);
        if (!okNum || (int)v < d->min || (int)v > d->max) {
            wchar_t m[64];
            swprintf(m, 64, L"%d~%d 사이의 숫자를 입력하세요.", d->min, d->max);
            bad(h, ID_PROMPT, m);
            return;
        }
        d->value = (int)v;
        d->ok = 1;
        d->b.done = 1;
    }
}

int promptNumber(HWND owner, const wchar_t *title, const wchar_t *label,
                        int initial, int min, int max, int *out)
{
    NumDlg d;
    memset(&d, 0, sizeof(d));
    d.b.onCreate = numCreate;
    d.b.onCommand = numCommand;
    d.label = label;
    d.initial = initial;
    d.min = min;
    d.max = max;
    runDialog(owner, title, 340, 150, &d.b);
    if (d.ok) *out = d.value;
    return d.ok;
}

/* ---------------------------------------------------------------- G5: 글 보기 창 (폐기 통계) */

typedef struct { DlgBase b; const wchar_t *text; } TextDlg;

static void textCreate(HWND h, DlgBase *base)
{
    TextDlg *d = (TextDlg *)base;
    mk(h, L"STATIC", d->text, SS_LEFT, 0, 20, 20, 380, 190);
    mk(h, L"BUTTON", L"닫기", BS_DEFPUSHBUTTON | WS_TABSTOP, IDOK, 316, 220, 88, 30);
}

static void textCommand(HWND h, DlgBase *base, int id, int code)
{
    (void)h;
    (void)code;
    if (id == IDOK || id == IDCANCEL) base->done = 1;
}

void textDialog(HWND owner, const wchar_t *title, const wchar_t *text)
{
    TextDlg d;
    memset(&d, 0, sizeof(d));
    d.b.onCreate = textCreate;
    d.b.onCommand = textCommand;
    d.text = text;
    runDialog(owner, title, 424, 266, &d.b);
}
