/* Student Money Tracker: a small website served by a C program */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
#define CLOSE closesocket
#else
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#define CLOSE close
#endif


#define MAX 100
struct Entry { char desc[40]; char cat[12]; double amount; int week; };
struct Entry list[MAX];
int count = 0, week = 1;
double allowance = 0, budget = 0;
const char *cats[] = {"Food", "Transport", "Data", "Other"};
const char *colors[] = {"#ff9f43", "#00d2d3", "#a55eea", "#54a0ff"};
char page[60000];
int len = 0;
#define ADD(...) (len += snprintf(page + len, sizeof page - len, __VA_ARGS__))

void save(void) {
    FILE *f = fopen("tracker_data.txt", "w");
    if (!f) return;
    fprintf(f, "%.2f %.2f %d\n", allowance, budget, week);
    for (int i = 0; i < count; i++)
        fprintf(f, "%d %.2f %s %s\n", list[i].week, list[i].amount, list[i].cat, list[i].desc);
    fclose(f);
}

void load(void) {
    FILE *f = fopen("tracker_data.txt", "r");
    if (!f) return;
    if (fscanf(f, "%lf %lf %d", &allowance, &budget, &week) == 3)
        while (count < MAX && fscanf(f, "%d %lf %11s %39[^\n]", &list[count].week,
               &list[count].amount, list[count].cat, list[count].desc) == 4)
            count++;
    fclose(f);
}

/* Copies the value of one form field from the URL, decoding it */
void field(const char *q, const char *name, char *out, int size) {
    int n = 0, k = strlen(name);
    while (q && !(strncmp(q, name, k) == 0 && q[k] == '=')) {
        q = strchr(q, '&');
        if (q) q++;
    }
    if (q)
        for (q += k + 1; *q && *q != '&' && n < size - 1; q++) {
            char c = *q;
            unsigned hex;
            if (c == '+') c = ' ';
            else if (c == '%' && sscanf(q + 1, "%2x", &hex) == 1 && q[1] && q[2]) {
                c = (char)hex;
                q += 2;
            }
            if ((unsigned char)c >= 32 && !strchr("<>&\"", c)) out[n++] = c;
        }
    out[n] = '\0';
}

double number(const char *q, const char *name) {
    char t[32];
    field(q, name, t, sizeof t);
    double v = atof(t);
    return (v > 0 && v <= 100000000) ? v : 0;
}

void action(const char *path, const char *q) {
    double amt = number(q, "amt");
    int w = (int)number(q, "week");
    if (!strcmp(path, "/allowance")) allowance += amt;
    else if (!strcmp(path, "/budget") && amt) budget = amt;
    else if (!strcmp(path, "/week") && w) week = w;
    else if (!strcmp(path, "/delete")) {
        int id = (int)number(q, "id") - 1;
        if (id >= 0 && id < count) {
            for (int i = id; i < count - 1; i++) list[i] = list[i + 1];
            count--;
        }
    } else if (!strcmp(path, "/expense") && amt && w && count < MAX) {
        struct Entry *e = &list[count];
        field(q, "desc", e->desc, sizeof e->desc);
        if (!e->desc[0] || e->desc[0] == ' ') strcpy(e->desc, "Expense");
        field(q, "cat", e->cat, sizeof e->cat);
        int ok = 0;
        for (int i = 0; i < 4; i++) ok |= !strcmp(e->cat, cats[i]);
        if (!ok) strcpy(e->cat, "Other");
        e->amount = amt;
        e->week = week = w;
        count++;
    }
    save();
}

void bar(double part, double whole, const char *color) {
    double p = whole > 0 ? part / whole * 100 : 0;
    ADD("<div class=bar><i style='width:%.0f%%;background:%s'></i></div>", p > 100 ? 100 : p, color);
}

void build(void) {
    double spent = 0, wk = 0, by[4] = {0};
    for (int i = 0; i < count; i++) {
        spent += list[i].amount;
        if (list[i].week != week) continue;
        wk += list[i].amount;
        for (int c = 0; c < 4; c++)
            if (!strcmp(list[i].cat, cats[c])) by[c] += list[i].amount;
    }
    len = 0;
    ADD("<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
        "<title>Student Money Tracker</title><style>"
        "body{margin:0 auto;max-width:900px;padding:20px;background:#07101f;color:#eef4ff;font-family:system-ui}"
        "h1{color:#4fd8ff}.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:14px}"
        ".card{background:#111d33;border:1px solid #23375c;border-radius:16px;padding:18px;margin-bottom:14px}"
        ".big{font-size:36px;font-weight:700;color:#5ee68a}input,select,button{width:100%%;box-sizing:border-box;"
        "padding:12px;margin-top:8px;border-radius:10px;border:1px solid #33507f;background:#07101f;color:#fff}"
        "button{background:#2457e6;font-weight:700;cursor:pointer}button:hover{background:#3d70ff}"
        ".bar{height:12px;background:#23375c;border-radius:9px;margin:6px 0 12px}.bar i{display:block;height:100%%;border-radius:9px}"
        "a{color:#ff7b7b;float:right}p.row{border-bottom:1px solid #23375c;padding-bottom:8px}</style>"
        "<h1>Student Money Tracker</h1>");
    ADD("<div class=grid><div class=card>Balance<div class=big>N%.2f</div>Allowance N%.2f<br>Spent N%.2f</div>",
        allowance - spent, allowance, spent);
    ADD("<div class=card>Week %d spending<div class=big>N%.2f</div>Budget N%.2f", week, wk, budget);
    bar(wk, budget, wk >= 0.8 * budget ? "#ff6b6b" : "#5ee68a");
    if (budget > 0 && wk > budget) ADD("<b style='color:#ff6b6b'>Over budget!</b>");
    else if (budget > 0 && wk >= 0.8 * budget) ADD("<b style='color:#ffd451'>Warning: close to your budget</b>");
    ADD("<form action=/week><input name=week type=number min=1 value=%d><button>View week</button></form></div></div>", week);
    ADD("<div class=grid><form class=card action=/expense><b>Record expense</b>"
        "<input name=desc maxlength=39 placeholder=Description required><select name=cat>");
    for (int c = 0; c < 4; c++) ADD("<option>%s</option>", cats[c]);
    ADD("</select><input name=amt type=number min=1 placeholder=Amount required>"
        "<input name=week type=number min=1 value=%d required><button>Save expense</button></form><div>", week);
    ADD("<form class=card action=/allowance><b>Add allowance</b><input name=amt type=number min=1 required><button>Add</button></form>"
        "<form class=card action=/budget><b>Weekly budget</b><input name=amt type=number min=1 required><button>Set</button></form></div></div>");
    ADD("<div class=card><b>Where week %d money went</b>", week);
    for (int c = 0; c < 4; c++) {
        ADD("<div>%s: N%.2f</div>", cats[c], by[c]);
        bar(by[c], wk, colors[c]);
    }
    ADD("</div><div class=card><b>Week %d expenses</b>", week);
    for (int i = 0; i < count; i++)
        if (list[i].week == week)
            ADD("<p class=row>%s (%s): N%.2f <a href='/delete?id=%d'>Delete</a></p>",
                list[i].desc, list[i].cat, list[i].amount, i + 1);
    ADD("</div>");
}

int main(void) {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    DWORD wait = 1000;
#else
    struct timeval wait = {1, 0};
#endif
    load();
    int server = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(server, (struct sockaddr *)&addr, sizeof addr) != 0 || listen(server, 10) != 0) {
        printf("Could not start. Is port 8080 already in use?\n");
        return 1;
    }
    printf("Open http://localhost:8080 in your browser\n");
    fflush(stdout);
    while (1) {
        int client = accept(server, NULL, NULL);
        if (client < 0) continue;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char *)&wait, sizeof wait);
        char req[4096], url[1024], head[200];
        int n = recv(client, req, sizeof req - 1, 0);
        if (n > 0) {
            req[n] = '\0';
            if (sscanf(req, "GET %1023s", url) == 1) {
                char *q = strchr(url, '?');
                if (q) *q++ = '\0';
                if (strcmp(url, "/") != 0) {
                    action(url, q);
                    const char *back = "HTTP/1.1 303 See Other\r\nLocation: /\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
                    send(client, back, strlen(back), 0);
                } else {
                    build();
                    sprintf(head, "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: %d\r\nConnection: close\r\n\r\n", (int)strlen(page));
                    send(client, head, strlen(head), 0);
                    send(client, page, strlen(page), 0);
                }
            }
        }
        CLOSE(client);
    }
}
