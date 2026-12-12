/* dlg_recipe.c
 * 담당: 최민솔
 * 설명: 레시피 추가 대화상자 (G4). 재료 최대 10개와 조리 순서를 입력받아 저장한다.
 */
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#include "dlg_recipe.h"
#include "gui_dialog.h"
#include "recipe.h"
#include "guide.h"
 /* ---------------------------------------------------------------- G4: 레시피 추가 창 */

typedef struct { DlgBase b; int added; wchar_t addedName[64]; } RecipeDlg;

static void recipeCreate(HWND h, DlgBase* base)
{
    int i, c, r;
    wchar_t num[8];

    (void)base;
    mk(h, L"STATIC", L"요리 이름", SS_LEFT, 0, 16, 22, 80, 22);
    mk(h, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, ID_RNAME, 100, 18, 230, 26);
    mk(h, L"STATIC", L"재료 이름과 필요 수량 (1~10개, 안 쓰는 칸은 비워 두세요)", SS_LEFT, 0, 16, 60, 568, 22);

    for (i = 0; i < MAX_ING; i++) {
        c = i / 5;                                      /* 왼쪽 열 0~4, 오른쪽 열 5~9 */
        r = i % 5;
        swprintf(num, 8, L"%d", i + 1);
        mk(h, L"STATIC", num, SS_RIGHT, 0, 16 + c * 290, 92 + r * 32 + 4, 20, 22);
        mk(h, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, ID_ING_NAME + i, 42 + c * 290, 92 + r * 32, 150, 26);
        mk(h, L"EDIT", L"", ES_AUTOHSCROLL | ES_NUMBER | WS_TABSTOP, ID_ING_QTY + i, 198 + c * 290, 92 + r * 32, 48, 26);
        mk(h, L"STATIC", L"개", SS_LEFT, 0, 252 + c * 290, 92 + r * 32 + 4, 20, 22);
    }

    mk(h, L"STATIC", L"조리 순서 (선택, 한 줄에 한 단계씩, 최대 20단계)", SS_LEFT, 0, 16, 262, 568, 22);
    mk(h, L"EDIT", L"", ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP,
        ID_STEPS, 16, 286, 568, 100);
    mk(h, L"BUTTON", L"추가", BS_DEFPUSHBUTTON | WS_TABSTOP, IDOK, 400, 400, 88, 30);
    mk(h, L"BUTTON", L"취소", BS_PUSHBUTTON | WS_TABSTOP, IDCANCEL, 496, 400, 88, 30);
    SetFocus(GetDlgItem(h, ID_RNAME));
}

static void recipeCommand(HWND h, DlgBase* base, int id, int code)
{
    RecipeDlg* d = (RecipeDlg*)base;
    (void)code;

    if (id == IDCANCEL) { d->b.done = 1; return; }
    if (id == IDOK) {
        Recipe rc;
        char steps[MAX_STEPS][STEP_LEN];
        int nSteps = 0, i;
        wchar_t w[96], m[160], buf[6000], * p;
        ResultCode r;

        memset(&rc, 0, sizeof(rc));
        if (!readName(h, ID_RNAME, L"요리 이름", rc.name)) return;

        for (i = 0; i < MAX_ING; i++) {
            wchar_t nm[96], qt[32];
            BOOL okNum = FALSE;
            UINT q;
            GetDlgItemTextW(h, ID_ING_NAME + i, nm, 96);
            GetDlgItemTextW(h, ID_ING_QTY + i, qt, 32);
            trim(nm);
            trim(qt);
            if (nm[0] == L'\0' && qt[0] == L'\0') continue;          /* 빈 칸 */
            if (nm[0] == L'\0') {
                swprintf(m, 160, L"재료 %d의 이름을 입력하세요.", i + 1);
                bad(h, ID_ING_NAME + i, m);
                return;
            }
            if (hasSpace(nm) || !wideToAnsi(nm, rc.ingredients[rc.ingCount], NAME_LEN)) {
                swprintf(m, 160, L"재료 %d의 이름에는 공백을 넣을 수 없고 한글 14자 이내여야 합니다.", i + 1);
                bad(h, ID_ING_NAME + i, m);
                return;
            }
            q = GetDlgItemInt(h, ID_ING_QTY + i, &okNum, FALSE);
            if (!okNum || q < 1 || q > 99) {
                swprintf(m, 160, L"재료 %d의 필요 수량은 1~99 사이의 숫자로 입력하세요.", i + 1);
                bad(h, ID_ING_QTY + i, m);
                return;
            }
            rc.amounts[rc.ingCount] = (int)q;
            rc.ingCount++;
        }
        if (rc.ingCount == 0) {
            bad(h, ID_ING_NAME, L"재료를 한 개 이상 입력하세요.");
            return;
        }
        rc.isCustom = 1;

        /* 조리 순서: 줄마다 한 단계. 레시피를 추가하기 전에 먼저 검사한다 */
        GetDlgItemTextW(h, ID_STEPS, buf, 6000);
        p = buf;
        while (*p) {
            wchar_t* e = p, save;
            while (*e && *e != L'\r' && *e != L'\n') e++;
            save = *e;
            *e = L'\0';
            trim(p);
            if (p[0] != L'\0') {
                if (nSteps >= MAX_STEPS) {
                    bad(h, ID_STEPS, L"조리 순서는 최대 20단계까지 입력할 수 있습니다.");
                    return;
                }
                if (!wideToAnsi(p, steps[nSteps], STEP_LEN)) {
                    swprintf(m, 160, L"%d번째 단계가 너무 깁니다. (한글 127자 이내)", nSteps + 1);
                    bad(h, ID_STEPS, m);
                    return;
                }
                nSteps++;
            }
            if (save == L'\0') break;
            p = e + 1;
        }

        r = addRecipe(&g_app->recipes, &rc);
        if (r == RC_NO_MEMORY) {
            msg(h, L"메모리가 부족합니다.", MB_ICONERROR);
            return;
        }
        if (r != RC_OK) {
            bad(h, ID_RNAME, L"같은 이름의 레시피가 이미 있습니다.");
            return;
        }
        if (nSteps > 0 && addRecipeSteps(rc.name, steps, nSteps) != RC_OK)
            msg(h, L"레시피는 추가했지만 조리 순서를 저장하지 못했습니다.", MB_ICONWARNING);

        GetDlgItemTextW(h, ID_RNAME, w, 96);
        trim(w);
        wcsncpy(d->addedName, w, 63);
        d->added = 1;
        d->b.done = 1;
    }
}

/* 레시피를 추가했으면 1 */
int recipeDialog(HWND owner, wchar_t* addedName, int nameLen)
{
    RecipeDlg d;
    memset(&d, 0, sizeof(d));
    d.b.onCreate = recipeCreate;
    d.b.onCommand = recipeCommand;
    runDialog(owner, L"레시피 추가", 600, 446, &d.b);
    if (d.added && addedName) {
        wcsncpy(addedName, d.addedName, nameLen - 1);
        addedName[nameLen - 1] = L'\0';
    }
    return d.added;
}
