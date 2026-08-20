// ==WindhawkMod==
// @id              github-desktop-heatmap
// @name            GitHub Desktop Heatmap
// @description     Displays a GitHub contribution heatmap on the Windows desktop.
// @version         0.1
// @author          Omkar
// @github          https://github.com/jomkarrr
// @include         windhawk.exe
// @compilerOptions -lgdi32 -luser32 -lshell32 -lwinhttp
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*...*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- username: ""
  $name: GitHub Username
  $description: GitHub username whose contribution calendar will be displayed.

- token: ""
  $name: GitHub Token
  $description: Personal access token used to access the GitHub API.

- refreshMinutes: 60
  $name: Refresh Interval
  $description: Number of minutes between GitHub data refreshes.

- squareSize: 11
  $name: Square Size
  $description: Size of each contribution square in pixels.

- squareGap: 3
  $name: Square Gap
  $description: Space between contribution squares.

- xPosition: 40
  $name: X Position
  $description: Horizontal position of the heatmap.

- yPosition: 40
  $name: Y Position
  $description: Vertical position of the heatmap.

- showLabels: true
  $name: Show Labels
  $description: Display month and weekday labels.
*/
// ==/WindhawkModSettings==

#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>

struct Settings {
    wchar_t username[128];
    wchar_t token[512];

    int refreshMinutes;
    int squareSize;
    int squareGap;
    int xPosition;
    int yPosition;
    bool showLabels;
};
struct ContributionDay {
    int contributionCount;
    int weekday;
    int level;
    wchar_t date[16];
    wchar_t color[8];
};

ContributionDay g_contributionDays[400]{};
int g_contributionDayCount = 0;

Settings settings{};

void LoadSettings() {
    // Load GitHub username.
    PCWSTR username =
        Wh_GetStringSetting(L"username");

    if (username) {
        int i = 0;

        while (
            username[i] != L'\0' &&
            i < ARRAYSIZE(settings.username) - 1
        ) {
            settings.username[i] =
                username[i];
            i++;
        }

        settings.username[i] = L'\0';

        Wh_FreeStringSetting(username);
    } else {
        settings.username[0] = L'\0';
    }


    // Load GitHub token.
    PCWSTR token =
        Wh_GetStringSetting(L"token");

    if (token) {
        int i = 0;

        while (
            token[i] != L'\0' &&
            i < ARRAYSIZE(settings.token) - 1
        ) {
            settings.token[i] =
                token[i];
            i++;
        }

        settings.token[i] = L'\0';

        Wh_FreeStringSetting(token);
    } else {
        settings.token[0] = L'\0';
    }


    // Load remaining settings.
    settings.refreshMinutes =
        Wh_GetIntSetting(L"refreshMinutes");

    settings.squareSize =
        Wh_GetIntSetting(L"squareSize");

    settings.squareGap =
        Wh_GetIntSetting(L"squareGap");

    settings.xPosition =
        Wh_GetIntSetting(L"xPosition");

    settings.yPosition =
        Wh_GetIntSetting(L"yPosition");

    settings.showLabels =
        Wh_GetIntSetting(L"showLabels");


    // Validate settings.
    if (settings.refreshMinutes < 5)
        settings.refreshMinutes = 5;

    if (settings.squareSize < 5)
        settings.squareSize = 5;

    if (settings.squareGap < 0)
        settings.squareGap = 0;


    // Diagnostic logging.
    // IMPORTANT: Never log the actual GitHub token.
    Wh_Log(
        L"Settings loaded: username='%s', token=%s, refresh=%d, size=%d, gap=%d, x=%d, y=%d",
        settings.username,
        settings.token[0] != L'\0'
            ? L"configured"
            : L"NOT configured",
        settings.refreshMinutes,
        settings.squareSize,
        settings.squareGap,
        settings.xPosition,
        settings.yPosition
    );
}
/*
 * Stage 1:
 * We only initialize the tool and verify that Windhawk
 * can load our custom GitHub heatmap mod.
 *
 * The actual desktop renderer and GitHub API will be added
 * in the next stages.
 */
// ============================================================================
// GitHub API
// ============================================================================

// ============================================================================
// GitHub API + Response Parser
// ============================================================================

bool ParseGitHubResponse(const char* response) {

    g_contributionDayCount = 0;

    const char* p =
        strstr(
            response,
            "\"contributionDays\""
        );

    if (!p) {

        Wh_Log(
            L"contributionDays not found"
        );

        return false;
    }


    while (
        g_contributionDayCount < 400
    ) {

        p =
            strstr(
                p,
                "\"contributionCount\""
            );

        if (!p) {
            break;
        }


        ContributionDay& day =
            g_contributionDays[
                g_contributionDayCount
            ];


        // ============================================================
        // Initialize day
        // ============================================================

        day.contributionCount = 0;

        day.weekday = 0;

        day.level = 0;

        day.date[0] = L'\0';

        day.color[0] = L'\0';


        // ============================================================
        // CONTRIBUTION COUNT
        // ============================================================

        const char* countColon =
            strchr(
                p,
                ':'
            );

        if (!countColon) {
            break;
        }

        countColon++;


        while (
            *countColon == ' '
        ) {
            countColon++;
        }


        day.contributionCount =
            atoi(
                countColon
            );


        // ============================================================
        // DATE
        // ============================================================

        const char* dateStart =
            strstr(
                p,
                "\"date\""
            );

        if (!dateStart) {
            break;
        }


        const char* dateColon =
            strchr(
                dateStart,
                ':'
            );

        if (!dateColon) {
            break;
        }


        dateColon++;


        while (
            *dateColon == ' ' ||
            *dateColon == '"'
        ) {
            dateColon++;
        }


        int dateIndex = 0;


        while (
            dateColon[dateIndex] != '\0' &&
            dateColon[dateIndex] != '"' &&
            dateIndex < 10
        ) {

            day.date[dateIndex] =
                (wchar_t)dateColon[dateIndex];

            dateIndex++;
        }


        day.date[dateIndex] =
            L'\0';


        // ============================================================
        // COLOR
        // ============================================================

        const char* colorStart =
            strstr(
                dateStart,
                "\"color\""
            );


        if (colorStart) {

            const char* colorColon =
                strchr(
                    colorStart,
                    ':'
                );


            if (colorColon) {

                colorColon++;


                while (
                    *colorColon == ' ' ||
                    *colorColon == '"'
                ) {
                    colorColon++;
                }


                // GitHub color format:
                //
                // #RRGGBB
                //
                // Copy exactly 7 characters.

                int colorIndex = 0;


                while (
                    colorColon[colorIndex] != '\0' &&
                    colorColon[colorIndex] != '"' &&
                    colorIndex < 7
                ) {

                    day.color[colorIndex] =
                        (wchar_t)colorColon[colorIndex];

                    colorIndex++;
                }


                day.color[colorIndex] =
                    L'\0';
            }
        }


        // ============================================================
        // WEEKDAY
        // ============================================================

        const char* weekdayStart =
            strstr(
                dateStart,
                "\"weekday\""
            );


        if (weekdayStart) {

            const char* weekdayColon =
                strchr(
                    weekdayStart,
                    ':'
                );


            if (weekdayColon) {

                weekdayColon++;


                while (
                    *weekdayColon == ' '
                ) {
                    weekdayColon++;
                }


                day.weekday =
                    atoi(
                        weekdayColon
                    );


                if (
                    day.weekday < 0 ||
                    day.weekday > 6
                ) {

                    day.weekday = 0;
                }
            }
        }


        // ============================================================
        // CONTRIBUTION LEVEL
        // ============================================================

        const char* levelStart =
            strstr(
                dateStart,
                "\"contributionLevel\""
            );


        if (levelStart) {

            const char* levelColon =
                strchr(
                    levelStart,
                    ':'
                );


            if (levelColon) {

                levelColon++;


                while (
                    *levelColon == ' ' ||
                    *levelColon == '"'
                ) {
                    levelColon++;
                }


                if (
                    strncmp(
                        levelColon,
                        "NONE",
                        4
                    ) == 0
                ) {

                    day.level = 0;
                }

                else if (
                    strncmp(
                        levelColon,
                        "FIRST_QUARTILE",
                        14
                    ) == 0
                ) {

                    day.level = 1;
                }

                else if (
                    strncmp(
                        levelColon,
                        "SECOND_QUARTILE",
                        15
                    ) == 0
                ) {

                    day.level = 2;
                }

                else if (
                    strncmp(
                        levelColon,
                        "THIRD_QUARTILE",
                        14
                    ) == 0
                ) {

                    day.level = 3;
                }

                else if (
                    strncmp(
                        levelColon,
                        "FOURTH_QUARTILE",
                        15
                    ) == 0
                ) {

                    day.level = 4;
                }
            }
        }


        // ============================================================
        // Debug log for first few days
        // ============================================================

        if (
            g_contributionDayCount < 3
        ) {

            Wh_Log(
                L"Day %d: count=%d level=%d weekday=%d date=%s color=%s",
                g_contributionDayCount,
                day.contributionCount,
                day.level,
                day.weekday,
                day.date,
                day.color
            );
        }


        g_contributionDayCount++;


        p =
            dateStart + 6;
    }


    // ================================================================
    // Summary
    // ================================================================

    Wh_Log(
        L"Parsed %d contribution days",
        g_contributionDayCount
    );


    if (
        g_contributionDayCount > 0
    ) {

        Wh_Log(
            L"First day: count=%d level=%d weekday=%d date=%s color=%s",
            g_contributionDays[0].contributionCount,
            g_contributionDays[0].level,
            g_contributionDays[0].weekday,
            g_contributionDays[0].date,
            g_contributionDays[0].color
        );


        Wh_Log(
            L"Last day: count=%d level=%d weekday=%d date=%s color=%s",
            g_contributionDays[
                g_contributionDayCount - 1
            ].contributionCount,

            g_contributionDays[
                g_contributionDayCount - 1
            ].level,

            g_contributionDays[
                g_contributionDayCount - 1
            ].weekday,

            g_contributionDays[
                g_contributionDayCount - 1
            ].date,

            g_contributionDays[
                g_contributionDayCount - 1
            ].color
        );
    }


    return
        g_contributionDayCount > 0;
}

bool FetchGitHubData() {
    Wh_Log(
        L"Starting GitHub API request..."
    );

    const wchar_t* host =
        L"api.github.com";

    const wchar_t* path =
        L"/graphql";


    // ------------------------------------------------------------
    // Open WinHTTP session
    // ------------------------------------------------------------

    HINTERNET session =
        WinHttpOpen(
            L"GitHubDesktopHeatmap/1.0",
            WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0
        );

    if (!session) {

        Wh_Log(
            L"WinHttpOpen failed: %u",
            GetLastError()
        );

        return false;
    }


    // ------------------------------------------------------------
    // Connect to GitHub
    // ------------------------------------------------------------

    HINTERNET connection =
        WinHttpConnect(
            session,
            host,
            INTERNET_DEFAULT_HTTPS_PORT,
            0
        );

    if (!connection) {

        Wh_Log(
            L"WinHttpConnect failed: %u",
            GetLastError()
        );

        WinHttpCloseHandle(session);

        return false;
    }


    // ------------------------------------------------------------
    // Create POST request
    // ------------------------------------------------------------

    HINTERNET request =
        WinHttpOpenRequest(
            connection,
            L"POST",
            path,
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            WINHTTP_FLAG_SECURE
        );

    if (!request) {

        Wh_Log(
            L"WinHttpOpenRequest failed: %u",
            GetLastError()
        );

        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);

        return false;
    }


    // ------------------------------------------------------------
    // GraphQL query
    // ------------------------------------------------------------

    wchar_t queryWide[4096]{};

    wsprintfW(
        queryWide,
        L"{\"query\":\"query { user(login: \\\"%s\\\") { contributionsCollection { contributionCalendar { totalContributions weeks { contributionDays { contributionCount date color contributionLevel weekday } } } } } }\"}",
        settings.username
    );


    // ------------------------------------------------------------
    // Convert JSON from UTF-16 to UTF-8
    // ------------------------------------------------------------

    int utf8Length =
        WideCharToMultiByte(
            CP_UTF8,
            0,
            queryWide,
            -1,
            nullptr,
            0,
            nullptr,
            nullptr
        );

    if (utf8Length <= 0) {

        Wh_Log(
            L"UTF-8 conversion size calculation failed: %u",
            GetLastError()
        );

        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);

        return false;
    }


    char* queryUtf8 =
        new char[utf8Length];


    WideCharToMultiByte(
        CP_UTF8,
        0,
        queryWide,
        -1,
        queryUtf8,
        utf8Length,
        nullptr,
        nullptr
    );


    // ------------------------------------------------------------
    // HTTP headers
    // ------------------------------------------------------------

    wchar_t headers[1024]{};

    wsprintfW(
        headers,
        L"Content-Type: application/json; charset=utf-8\r\n"
        L"Accept: application/json\r\n"
        L"Authorization: bearer %s\r\n"
        L"User-Agent: GitHubDesktopHeatmap\r\n",
        settings.token
    );


    DWORD bodyLength =
        (DWORD)strlen(queryUtf8);


    // ------------------------------------------------------------
    // Send request
    // ------------------------------------------------------------

    BOOL result =
        WinHttpSendRequest(
            request,
            headers,
            (DWORD)-1L,
            queryUtf8,
            bodyLength,
            bodyLength,
            0
        );


    delete[] queryUtf8;


    if (!result) {

        Wh_Log(
            L"WinHttpSendRequest failed: %u",
            GetLastError()
        );

        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);

        return false;
    }


    // ------------------------------------------------------------
    // Receive response
    // ------------------------------------------------------------

    result =
        WinHttpReceiveResponse(
            request,
            nullptr
        );

    if (!result) {

        Wh_Log(
            L"WinHttpReceiveResponse failed: %u",
            GetLastError()
        );

        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);

        return false;
    }


    // ------------------------------------------------------------
    // HTTP status
    // ------------------------------------------------------------

    DWORD statusCode = 0;
    DWORD statusSize = sizeof(statusCode);

    WinHttpQueryHeaders(
        request,
        WINHTTP_QUERY_STATUS_CODE |
        WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,
        &statusCode,
        &statusSize,
        WINHTTP_NO_HEADER_INDEX
    );

    Wh_Log(
        L"GitHub HTTP status: %u",
        statusCode
    );


    // ------------------------------------------------------------
    // Read response
    // ------------------------------------------------------------

    char response[65536]{};

    DWORD totalRead = 0;

    while (
        totalRead < sizeof(response) - 1
    ) {

        DWORD available = 0;

        if (!WinHttpQueryDataAvailable(
                request,
                &available
            )) {

            Wh_Log(
                L"WinHttpQueryDataAvailable failed: %u",
                GetLastError()
            );

            break;
        }

        if (available == 0) {
            break;
        }

        DWORD remaining =
            (DWORD)sizeof(response) -
            totalRead -
            1;

        DWORD toRead =
            available < remaining
                ? available
                : remaining;

        DWORD bytesRead = 0;

        if (!WinHttpReadData(
                request,
                response + totalRead,
                toRead,
                &bytesRead
            )) {

            Wh_Log(
                L"WinHttpReadData failed: %u",
                GetLastError()
            );

            break;
        }

        if (bytesRead == 0) {
            break;
        }

        totalRead += bytesRead;
    }


    response[totalRead] = '\0';


    Wh_Log(
        L"GitHub response received: %u bytes",
        totalRead
    );


    // ------------------------------------------------------------
    // Parse GitHub contribution calendar
    // ------------------------------------------------------------

    if (statusCode == 200) {

        Wh_Log(
            L"GitHub API request successful!"
        );

        ParseGitHubResponse(
            response
        );

    } else {

        Wh_Log(
            L"GitHub API request failed."
        );

        Wh_Log(
            L"Response: %.500hs",
            response
        );
    }


    // ------------------------------------------------------------
    // Cleanup
    // ------------------------------------------------------------

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);


    return statusCode == 200;
}
// ============================================================================
// Desktop Heatmap Test Overlay
// ============================================================================

HWND g_overlayWindow = nullptr;


HANDLE g_overlayThread = nullptr;
DWORD g_overlayThreadId = 0;

HANDLE g_refreshThread = nullptr;
DWORD g_refreshThreadId = 0;

volatile bool g_stopRefreshThread = false;

const wchar_t* OVERLAY_CLASS_NAME =
    L"GitHubDesktopHeatmapOverlay";

LRESULT CALLBACK OverlayWindowProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
) {
    switch (msg) {

   case WM_PAINT: {
    PAINTSTRUCT ps{};

    HDC hdc =
        BeginPaint(
            hwnd,
            &ps
        );

    // ============================================================
    // GITHUB-STYLE LAYOUT
    // ============================================================

    // These values are intentionally fixed to give the graph
    // a consistent GitHub-like appearance.
    const int squareSize = 11;
    const int gap = 3;
    const int step = squareSize + gap;

    const int startX =
        settings.xPosition;

    const int startY =
        settings.yPosition;


    // ============================================================
    // TEXT SETTINGS
    // ============================================================

    SetBkMode(
        hdc,
        TRANSPARENT
    );

    SetTextColor(
        hdc,
        RGB(
            139,
            148,
            158
        )
    );


    HFONT font =
        CreateFontW(
            11,
            0,
            0,
            0,
            FW_NORMAL,
            FALSE,
            FALSE,
            FALSE,
            DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY,
            DEFAULT_PITCH,
            L"Segoe UI"
        );


    HGDIOBJ oldFont =
        SelectObject(
            hdc,
            font
        );


    // ============================================================
    // WEEKDAY LABELS
    // ============================================================

    const wchar_t* weekdayLabels[7] = {
        L"",
        L"Mon",
        L"",
        L"Wed",
        L"",
        L"Fri",
        L""
    };


    for (
        int row = 0;
        row < 7;
        row++
    ) {

        if (
            weekdayLabels[row][0] ==
            L'\0'
        ) {
            continue;
        }


        int y =
            startY +
            row * step;


        RECT labelRect{
            startX - 38,
            y,
            startX - 5,
            y + squareSize
        };


        DrawTextW(
            hdc,
            weekdayLabels[row],
            -1,
            &labelRect,
            DT_LEFT |
            DT_VCENTER |
            DT_SINGLELINE
        );
    }


    // ============================================================
    // CONTRIBUTION GRID
    // ============================================================

    int column = 0;

    int previousWeekday = -1;


    for (
        int i = 0;
        i < g_contributionDayCount;
        i++
    ) {

        ContributionDay& day =
            g_contributionDays[i];


        int row =
            day.weekday;


        if (
            row < 0 ||
            row > 6
        ) {
            row = 0;
        }


        // Start of the calendar.
        if (
            i == 0
        ) {

            column = 0;
        }

        // Weekday wrapped back to Sunday.
        else if (
            row <= previousWeekday
        ) {

            column++;
        }


        previousWeekday =
            row;


        int x =
            startX +
            column * step;


        int y =
            startY +
            row * step;


        // ========================================================
        // GITHUB COLOR
        // ========================================================

        COLORREF squareColor =
            RGB(
                22,
                27,
                34
            );


        if (
            day.color[0] == L'#' &&
            day.color[1] != L'\0'
        ) {

            unsigned int r = 0;
            unsigned int g = 0;
            unsigned int b = 0;


            // RED
            for (
                int j = 1;
                j <= 2;
                j++
            ) {

                wchar_t c =
                    day.color[j];

                r *= 16;

                if (
                    c >= L'0' &&
                    c <= L'9'
                ) {
                    r +=
                        c - L'0';
                }
                else if (
                    c >= L'a' &&
                    c <= L'f'
                ) {
                    r +=
                        c - L'a' + 10;
                }
                else if (
                    c >= L'A' &&
                    c <= L'F'
                ) {
                    r +=
                        c - L'A' + 10;
                }
            }


            // GREEN
            for (
                int j = 3;
                j <= 4;
                j++
            ) {

                wchar_t c =
                    day.color[j];

                g *= 16;

                if (
                    c >= L'0' &&
                    c <= L'9'
                ) {
                    g +=
                        c - L'0';
                }
                else if (
                    c >= L'a' &&
                    c <= L'f'
                ) {
                    g +=
                        c - L'a' + 10;
                }
                else if (
                    c >= L'A' &&
                    c <= L'F'
                ) {
                    g +=
                        c - L'A' + 10;
                }
            }


            // BLUE
            for (
                int j = 5;
                j <= 6;
                j++
            ) {

                wchar_t c =
                    day.color[j];

                b *= 16;

                if (
                    c >= L'0' &&
                    c <= L'9'
                ) {
                    b +=
                        c - L'0';
                }
                else if (
                    c >= L'a' &&
                    c <= L'f'
                ) {
                    b +=
                        c - L'a' + 10;
                }
                else if (
                    c >= L'A' &&
                    c <= L'F'
                ) {
                    b +=
                        c - L'A' + 10;
                }
            }


            squareColor =
                RGB(
                    r,
                    g,
                    b
                );
        }


        // ========================================================
        // ROUNDED CONTRIBUTION CELL
        // ========================================================

        HBRUSH brush =
            CreateSolidBrush(
                squareColor
            );


        HPEN pen =
            CreatePen(
                PS_NULL,
                0,
                squareColor
            );


        HGDIOBJ oldBrush =
            SelectObject(
                hdc,
                brush
            );


        HGDIOBJ oldPen =
            SelectObject(
                hdc,
                pen
            );


        RECT square{
            x,
            y,
            x + squareSize,
            y + squareSize
        };


        RoundRect(
            hdc,
            square.left,
            square.top,
            square.right,
            square.bottom,
            4,
            4
        );


        SelectObject(
            hdc,
            oldBrush
        );


        SelectObject(
            hdc,
            oldPen
        );


        DeleteObject(
            brush
        );


        DeleteObject(
            pen
        );
    }


    // ============================================================
    // MONTH LABELS
    // ============================================================

    const wchar_t* monthNames[13] = {
        L"",
        L"Jan",
        L"Feb",
        L"Mar",
        L"Apr",
        L"May",
        L"Jun",
        L"Jul",
        L"Aug",
        L"Sep",
        L"Oct",
        L"Nov",
        L"Dec"
    };


    int lastMonth = -1;
    int lastYear = -1;

    int lastLabelColumn = -4;


    for (
        int i = 0;
        i < g_contributionDayCount;
        i++
    ) {

        ContributionDay& day =
            g_contributionDays[i];


        if (
            day.date[0] == L'\0'
        ) {
            continue;
        }


        int year =
            (day.date[0] - L'0') * 1000 +
            (day.date[1] - L'0') * 100 +
            (day.date[2] - L'0') * 10 +
            (day.date[3] - L'0');


        int month =
            (day.date[5] - L'0') * 10 +
            (day.date[6] - L'0');


        if (
            month < 1 ||
            month > 12
        ) {
            continue;
        }


        if (
            month == lastMonth &&
            year == lastYear
        ) {
            continue;
        }


        // Calculate the actual calendar column.
        int currentColumn = 0;

        int previousDayWeekday = -1;


        for (
            int j = 0;
            j <= i;
            j++
        ) {

            int currentDayWeekday =
                g_contributionDays[j].weekday;


            if (
                j > 0 &&
                currentDayWeekday <=
                    previousDayWeekday
            ) {

                currentColumn++;
            }


            previousDayWeekday =
                currentDayWeekday;
        }


        // Avoid crowded month labels.
        if (
            currentColumn >=
            lastLabelColumn + 3
        ) {

            int x =
                startX +
                currentColumn * step;


            RECT monthRect{
                x,
                startY - 24,
                x + 45,
                startY - 4
            };


            DrawTextW(
                hdc,
                monthNames[month],
                -1,
                &monthRect,
                DT_LEFT |
                DT_SINGLELINE
            );


            lastLabelColumn =
                currentColumn;
        }


        lastMonth =
            month;

        lastYear =
            year;
    }


    // ============================================================
    // LEGEND
    // ============================================================

    const COLORREF legendColors[5] = {
        RGB(235, 237, 240),
        RGB(155, 233, 168),
        RGB(64, 196, 99),
        RGB(48, 161, 78),
        RGB(33, 110, 57)
    };


    // Place legend at the right/bottom of the graph.
    int legendX =
        startX +
        37 * step;


    int legendY =
        startY +
        7 * step +
        20;


    RECT lessRect{
        legendX - 35,
        legendY - 2,
        legendX,
        legendY + squareSize + 2
    };


    DrawTextW(
        hdc,
        L"Less",
        -1,
        &lessRect,
        DT_LEFT |
        DT_VCENTER |
        DT_SINGLELINE
    );


    for (
        int level = 0;
        level < 5;
        level++
    ) {

        int x =
            legendX +
            level * step;


        HBRUSH brush =
            CreateSolidBrush(
                legendColors[level]
            );


        RECT square{
            x,
            legendY,
            x + squareSize,
            legendY + squareSize
        };


        FillRect(
            hdc,
            &square,
            brush
        );


        DeleteObject(
            brush
        );
    }


    RECT moreRect{
        legendX + 5 * step,
        legendY - 2,
        legendX + 5 * step + 35,
        legendY + squareSize + 2
    };


    DrawTextW(
        hdc,
        L"More",
        -1,
        &moreRect,
        DT_LEFT |
        DT_VCENTER |
        DT_SINGLELINE
    );


    // ============================================================
    // CLEANUP
    // ============================================================

    SelectObject(
        hdc,
        oldFont
    );

    DeleteObject(
        font
    );


    EndPaint(
        hwnd,
        &ps
    );

    return 0;
}


    case WM_ERASEBKGND:
        return 1;


    case WM_NCHITTEST:

        // Keep the overlay completely
        // click-through.

        return HTTRANSPARENT;


    case WM_CLOSE:

        DestroyWindow(
            hwnd
        );

        return 0;


    case WM_DESTROY:

        PostQuitMessage(
            0
        );

        return 0;
    }


    return DefWindowProcW(
        hwnd,
        msg,
        wParam,
        lParam
    );
}


// Find the WorkerW window used by the Windows desktop.
HWND g_foundWorkerW = nullptr;

BOOL CALLBACK EnumDesktopWindowsProc(
    HWND hwnd,
    LPARAM lParam
) {
    wchar_t className[128]{};

    GetClassNameW(
        hwnd,
        className,
        ARRAYSIZE(className)
    );

    if (wcscmp(className, L"WorkerW") != 0) {
        return TRUE;
    }

    HWND shellView = FindWindowExW(
        hwnd,
        nullptr,
        L"SHELLDLL_DefView",
        nullptr
    );

    if (shellView) {
        g_foundWorkerW = hwnd;

        Wh_Log(
            L"Found WorkerW containing SHELLDLL_DefView: %p",
            hwnd
        );

        return FALSE;
    }

    return TRUE;
}

HWND FindDesktopWorkerW() {
    HWND progman = FindWindowW(L"Progman", nullptr);

    if (!progman) {
        Wh_Log(L"Progman window not found");
        return nullptr;
    }

    // Ask Explorer to create the WorkerW desktop window.
    DWORD_PTR result = 0;

    SendMessageTimeoutW(
        progman,
        0x052C,
        0,
        0,
        SMTO_NORMAL,
        1000,
        &result
    );

    // First try to find a WorkerW directly.
    HWND workerW = FindWindowExW(
        nullptr,
        nullptr,
        L"WorkerW",
        nullptr
    );

    if (workerW) {
        Wh_Log(
            L"WorkerW found directly: %p",
            workerW
        );

        return workerW;
    }

    // Enumerate all top-level WorkerW windows.
    g_foundWorkerW = nullptr;

    EnumWindows(
        EnumDesktopWindowsProc,
        0
    );

    if (g_foundWorkerW) {
        Wh_Log(
            L"WorkerW found through enumeration: %p",
            g_foundWorkerW
        );

        return g_foundWorkerW;
    }

    Wh_Log(L"No WorkerW found");

    return nullptr;
}

// Worker thread that owns the overlay window.
DWORD WINAPI RefreshThreadProc(LPVOID) {

    Wh_Log(L"GitHub refresh thread started");

    while (!g_stopRefreshThread) {

        // Convert minutes to milliseconds.
        DWORD waitTime =
            (DWORD)settings.refreshMinutes *
            60 *
            1000;

        // Don't use one huge Sleep().
        // Check every second so shutdown stays responsive.

        DWORD elapsed = 0;

        while (
            elapsed < waitTime &&
            !g_stopRefreshThread
        ) {
            Sleep(1000);
            elapsed += 1000;
        }

        if (g_stopRefreshThread) {
            break;
        }

        Wh_Log(
            L"Refreshing GitHub contribution data..."
        );

        bool success =
            FetchGitHubData();

        if (success) {

            Wh_Log(
                L"GitHub contribution data refreshed"
            );

            // Tell overlay to redraw using new data.
            if (g_overlayWindow) {

                InvalidateRect(
                    g_overlayWindow,
                    nullptr,
                    TRUE
                );
            }
        }
        else {

            Wh_Log(
                L"GitHub contribution refresh failed"
            );
        }
    }

    Wh_Log(
        L"GitHub refresh thread stopped"
    );

    return 0;
}
DWORD WINAPI OverlayThreadProc(LPVOID) {

    Wh_Log(
        L"Overlay thread started"
    );


    HINSTANCE instance =
        GetModuleHandleW(nullptr);


    // ============================================================
    // Register overlay window class
    // ============================================================

    WNDCLASSW wc{};

    wc.lpfnWndProc =
        OverlayWindowProc;

    wc.hInstance =
        instance;

    wc.lpszClassName =
        OVERLAY_CLASS_NAME;

    wc.hCursor =
        LoadCursorW(
            nullptr,
            IDC_ARROW
        );


    RegisterClassW(
        &wc
    );


    // ============================================================
    // Find desktop WorkerW
    // ============================================================

    HWND workerW =
        FindDesktopWorkerW();


    if (!workerW) {

        Wh_Log(
            L"Failed to find desktop WorkerW"
        );

        return 1;
    }


    Wh_Log(
        L"Desktop WorkerW found: %p",
        workerW
    );


    // ============================================================
    // Screen dimensions
    // ============================================================

    int screenWidth =
        GetSystemMetrics(
            SM_CXSCREEN
        );

    int screenHeight =
        GetSystemMetrics(
            SM_CYSCREEN
        );


    // ============================================================
    // Create overlay
    //
    // IMPORTANT:
    // No WS_EX_LAYERED
    // No WS_EX_TRANSPARENT
    //
    // This is a diagnostic test to make sure
    // the drawing itself is visible.
    // ============================================================

    g_overlayWindow =
        CreateWindowExW(
            WS_EX_TOOLWINDOW |
            WS_EX_NOACTIVATE,

            OVERLAY_CLASS_NAME,

            L"GitHub Desktop Heatmap",

            WS_POPUP,

            0,
            0,

            screenWidth,
            screenHeight,

            workerW,

            nullptr,

            instance,

            nullptr
        );


    if (!g_overlayWindow) {

        Wh_Log(
            L"CreateWindowEx failed: %u",
            GetLastError()
        );

        return 1;
    }


    Wh_Log(
        L"Overlay window created successfully: %p",
        g_overlayWindow
    );


    // ============================================================
    // Put overlay across desktop
    // ============================================================

    SetWindowPos(
        g_overlayWindow,

        HWND_BOTTOM,

        0,
        0,

        screenWidth,
        screenHeight,

        SWP_NOACTIVATE |
        SWP_SHOWWINDOW
    );


    // ============================================================
    // Show window
    // ============================================================

    ShowWindow(
        g_overlayWindow,
        SW_SHOWNOACTIVATE
    );


    UpdateWindow(
        g_overlayWindow
    );


    Wh_Log(
        L"Desktop heatmap overlay created: %p",
        g_overlayWindow
    );


    // ============================================================
    // Message loop
    // ============================================================

    MSG msg{};


    while (
        GetMessageW(
            &msg,
            nullptr,
            0,
            0
        ) > 0
    ) {

        TranslateMessage(
            &msg
        );

        DispatchMessageW(
            &msg
        );
    }


    // ============================================================
    // Cleanup
    // ============================================================

    if (g_overlayWindow) {

        DestroyWindow(
            g_overlayWindow
        );

        g_overlayWindow =
            nullptr;
    }


    UnregisterClassW(
        OVERLAY_CLASS_NAME,
        instance
    );


    Wh_Log(
        L"Overlay thread stopped"
    );


    return 0;
}


// ============================================================================
// Windhawk Tool Callbacks
// ============================================================================

BOOL WhTool_ModInit() {

    Wh_Log(
        L"GitHub Desktop Heatmap: initializing"
    );


    // ============================================================
    // Load settings
    // ============================================================

    LoadSettings();


    Wh_Log(
        L"GitHub username: %s",
        settings.username
    );


    Wh_Log(
        L"Refresh interval: %d minutes",
        settings.refreshMinutes
    );


    Wh_Log(
        L"GitHub token configured: %s",
        settings.token[0] != L'\0'
            ? L"YES"
            : L"NO"
    );


    // ============================================================
    // Initial GitHub data fetch
    // ============================================================

    FetchGitHubData();


    // ============================================================
    // Start desktop overlay thread
    // ============================================================

    g_overlayThread =
        CreateThread(
            nullptr,
            0,
            OverlayThreadProc,
            nullptr,
            0,
            &g_overlayThreadId
        );


    if (!g_overlayThread) {

        Wh_Log(
            L"Failed to create overlay thread: %u",
            GetLastError()
        );

        return FALSE;
    }


    // ============================================================
    // Start automatic GitHub refresh thread
    // ============================================================

    g_stopRefreshThread = false;


    g_refreshThread =
        CreateThread(
            nullptr,
            0,
            RefreshThreadProc,
            nullptr,
            0,
            &g_refreshThreadId
        );


    if (!g_refreshThread) {

        Wh_Log(
            L"Failed to create refresh thread: %u",
            GetLastError()
        );


        // Stop overlay thread because
        // initialization failed.

        PostThreadMessageW(
            g_overlayThreadId,
            WM_QUIT,
            0,
            0
        );


        WaitForSingleObject(
            g_overlayThread,
            INFINITE
        );


        CloseHandle(
            g_overlayThread
        );


        g_overlayThread =
            nullptr;

        g_overlayThreadId =
            0;


        return FALSE;
    }


    Wh_Log(
        L"Automatic GitHub refresh enabled: every %d minutes",
        settings.refreshMinutes
    );


    return TRUE;
}

void WhTool_ModSettingsChanged() {

    Wh_Log(
        L"GitHub Desktop Heatmap: settings changed"
    );

    LoadSettings();

    if (g_overlayWindow) {

        InvalidateRect(
            g_overlayWindow,
            nullptr,
            TRUE
        );
    }
}


void WhTool_ModUninit() {

    Wh_Log(
        L"GitHub Desktop Heatmap: shutting down"
    );


    // ============================================================
    // Stop automatic GitHub refresh thread
    // ============================================================

    g_stopRefreshThread = true;


    if (g_refreshThread) {

        WaitForSingleObject(
            g_refreshThread,
            INFINITE
        );

        CloseHandle(
            g_refreshThread
        );

        g_refreshThread =
            nullptr;

        g_refreshThreadId =
            0;
    }


    // ============================================================
    // Stop overlay thread
    // ============================================================

    if (g_overlayThread) {

        // Tell the overlay thread's
        // message loop to exit.

        PostThreadMessageW(
            g_overlayThreadId,
            WM_QUIT,
            0,
            0
        );


        // Wait until the overlay thread
        // has completely stopped.

        WaitForSingleObject(
            g_overlayThread,
            INFINITE
        );


        CloseHandle(
            g_overlayThread
        );


        g_overlayThread =
            nullptr;

        g_overlayThreadId =
            0;
    }
}


// -----------------------------------------------------------------------------
// Windhawk tool-mod launcher
// -----------------------------------------------------------------------------
//
// This allows the mod to run in a dedicated windhawk.exe process rather than
// being injected into Explorer.
//
// Based on Windhawk's official "Mods as tools" implementation.
// -----------------------------------------------------------------------------

bool g_isToolModProcessLauncher = false;
HANDLE g_toolModProcessMutex = nullptr;

void WINAPI EntryPoint_Hook() {
    Wh_Log(L">");
    ExitThread(0);
}

BOOL Wh_ModInit() {
    bool isService = false;
    bool isToolModProcess = false;
    bool isCurrentToolModProcess = false;

    int argc = 0;
    LPWSTR* argv =
        CommandLineToArgvW(GetCommandLine(), &argc);

    if (!argv) {
        Wh_Log(L"CommandLineToArgvW failed");
        return FALSE;
    }

    for (int i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"-service") == 0) {
            isService = true;
            break;
        }
    }

    for (int i = 1; i < argc - 1; i++) {
        if (wcscmp(argv[i], L"-tool-mod") == 0) {
            isToolModProcess = true;

            if (wcscmp(argv[i + 1], WH_MOD_ID) == 0) {
                isCurrentToolModProcess = true;
            }

            break;
        }
    }

    LocalFree(argv);

    if (isService) {
        return FALSE;
    }

    if (isCurrentToolModProcess) {
        g_toolModProcessMutex =
            CreateMutex(
                nullptr,
                TRUE,
                L"windhawk-tool-mod_" WH_MOD_ID
            );

        if (!g_toolModProcessMutex) {
            Wh_Log(L"CreateMutex failed");
            ExitProcess(1);
        }

        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            Wh_Log(L"Tool mod already running");
            ExitProcess(1);
        }

        if (!WhTool_ModInit()) {
            ExitProcess(1);
        }

        IMAGE_DOS_HEADER* dosHeader =
            (IMAGE_DOS_HEADER*)GetModuleHandle(nullptr);

        IMAGE_NT_HEADERS* ntHeaders =
            (IMAGE_NT_HEADERS*)(
                (BYTE*)dosHeader +
                dosHeader->e_lfanew
            );

        DWORD entryPointRVA =
            ntHeaders->OptionalHeader.AddressOfEntryPoint;

        void* entryPoint =
            (BYTE*)dosHeader + entryPointRVA;

        Wh_SetFunctionHook(
            entryPoint,
            (void*)EntryPoint_Hook,
            nullptr
        );

        return TRUE;
    }

    if (isToolModProcess) {
        return FALSE;
    }

    g_isToolModProcessLauncher = true;

    return TRUE;
}

void Wh_ModAfterInit() {
    if (!g_isToolModProcessLauncher) {
        return;
    }

    WCHAR currentProcessPath[MAX_PATH];

    switch (
        GetModuleFileName(
            nullptr,
            currentProcessPath,
            ARRAYSIZE(currentProcessPath)
        )
    ) {
        case 0:
        case ARRAYSIZE(currentProcessPath):
            Wh_Log(L"GetModuleFileName failed");
            return;
    }

    WCHAR commandLine[
        MAX_PATH +
        2 +
        (sizeof(L" -tool-mod \"" WH_MOD_ID "\"") /
         sizeof(WCHAR)) -
        1
    ];

    wsprintfW(
    commandLine,
    L"\"%s\" -tool-mod \"%s\"",
    currentProcessPath,
    WH_MOD_ID
);

    HMODULE kernelModule =
        GetModuleHandle(L"kernelbase.dll");

    if (!kernelModule) {
        kernelModule =
            GetModuleHandle(L"kernel32.dll");

        if (!kernelModule) {
            Wh_Log(L"No kernelbase.dll/kernel32.dll");
            return;
        }
    }

    using CreateProcessInternalW_t =
        BOOL(WINAPI*)(
            HANDLE,
            LPCWSTR,
            LPWSTR,
            LPSECURITY_ATTRIBUTES,
            LPSECURITY_ATTRIBUTES,
            WINBOOL,
            DWORD,
            LPVOID,
            LPCWSTR,
            LPSTARTUPINFO,
            LPPROCESS_INFORMATION,
            PHANDLE
        );

    CreateProcessInternalW_t
        pCreateProcessInternalW =
            (CreateProcessInternalW_t)
            GetProcAddress(
                kernelModule,
                "CreateProcessInternalW"
            );

    if (!pCreateProcessInternalW) {
        Wh_Log(L"No CreateProcessInternalW");
        return;
    }

    STARTUPINFO si{
        .cb = sizeof(STARTUPINFO),
        .dwFlags = STARTF_FORCEOFFFEEDBACK,
    };

    PROCESS_INFORMATION pi{};

    if (!pCreateProcessInternalW(
            nullptr,
            currentProcessPath,
            commandLine,
            nullptr,
            nullptr,
            FALSE,
            NORMAL_PRIORITY_CLASS,
            nullptr,
            nullptr,
            &si,
            &pi,
            nullptr
        )) {
        Wh_Log(L"CreateProcess failed");
        return;
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}

void Wh_ModSettingsChanged() {
    if (g_isToolModProcessLauncher) {
        return;
    }

    WhTool_ModSettingsChanged();
}

void Wh_ModUninit() {
    if (g_isToolModProcessLauncher) {
        return;
    }

    WhTool_ModUninit();

    ExitProcess(0);
}