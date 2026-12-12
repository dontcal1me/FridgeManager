/* expiry.c
 * 담당: 김기범
 * 설명: 날짜 계산, D-day, 임박순 정렬, 임박 알림 개수 계산 (F2, F4)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "expiry.h"

/* 오늘 날짜를 반환한다 */
Date getToday(void)
{
    time_t now = time(NULL);
    struct tm t;
    Date d;

    localtime_s(&t, &now);
    d.year = t.tm_year + 1900;
    d.month = t.tm_mon + 1;
    d.day = t.tm_mday;
    return d;
}

/* 윤년이면 1 */
static int isLeapYear(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

/* 올바른 날짜면 1, 아니면 0 (연도 2000~2100, 윤년과 월별 일수 반영) */
int isValidDate(Date d)
{
    static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int maxDay;

    if (d.year < 2000 || d.year > 2100) return 0;
    if (d.month < 1 || d.month > 12) return 0;
    maxDay = days[d.month - 1];
    if (d.month == 2 && isLeapYear(d.year)) maxDay = 29;
    return d.day >= 1 && d.day <= maxDay;
}

/* to - from 을 일 단위로 계산한다. 정오 기준 + 반올림으로 서머타임 문제를 피한다 */
int daysBetween(Date from, Date to)
{
    struct tm a = { 0 }, b = { 0 };
    double sec;

    a.tm_year = from.year - 1900; a.tm_mon = from.month - 1; a.tm_mday = from.day; a.tm_hour = 12;
    b.tm_year = to.year - 1900;   b.tm_mon = to.month - 1;   b.tm_mday = to.day;   b.tm_hour = 12;

    sec = difftime(mktime(&b), mktime(&a));
    return (int)(sec / 86400.0 + (sec >= 0 ? 0.5 : -0.5));
}

/* 유통기한까지 남은 일수. 지났으면 음수 */
int daysLeft(Date expire)
{
    return daysBetween(getToday(), expire);
}

/* qsort 비교 함수: 유통기한(연→월→일), 같으면 이름 순 */
static int compareFood(const void *p, const void *q)
{
    const Food *a = (const Food *)p;
    const Food *b = (const Food *)q;

    if (a->expire.year != b->expire.year)   return a->expire.year - b->expire.year;
    if (a->expire.month != b->expire.month) return a->expire.month - b->expire.month;
    if (a->expire.day != b->expire.day)     return a->expire.day - b->expire.day;
    return strcmp(a->name, b->name);
}

/* 유통기한이 빠른 순으로 정렬한다 */
void sortByExpiry(Fridge *f)
{
    if (f == NULL || f->items == NULL || f->count < 2) return;
    qsort(f->items, f->count, sizeof(Food), compareFood);
}

/* 기한 지난 재료 수와 임박 재료 수를 센다 (겹치지 않는다) */
void countAlerts(const Fridge *f, int *expired, int *soon)
{
    int i;
    if (expired) *expired = 0;
    if (soon) *soon = 0;
    if (f == NULL) return;

    for (i = 0; i < f->count; i++) {
        int d = daysLeft(f->items[i].expire);
        if (d < 0) { if (expired) (*expired)++; }
        else if (d <= ALERT_DAYS) { if (soon) (*soon)++; }
    }
}

/* D-3, D-DAY, D+2 형태의 문자열을 만든다 */
void formatDday(int days, char *buf, int bufLen)
{
    if (buf == NULL || bufLen <= 0) return;
    if (days > 0)       snprintf(buf, bufLen, "D-%d", days);
    else if (days == 0) snprintf(buf, bufLen, "D-DAY");
    else                snprintf(buf, bufLen, "D+%d", -days);
}
