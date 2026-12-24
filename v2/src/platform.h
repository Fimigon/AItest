// Window, keyboard, sound output and clock.
// Windows: Win32 API. Linux: the X11 wire protocol spoken directly over a
// socket (no libX11), and raw samples piped to the system's sound player.
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <string>
#include <thread>
#include <vector>

enum Key { K_UP, K_DOWN, K_LEFT, K_RIGHT, K_ATK, K_DASH, K_BUB, K_BOMB, K_USE, K_ESC, K_RESET, K_FULL, K_COUNT };

struct Input {
    bool down[K_COUNT] = {};
    bool hit[K_COUNT] = {};  // went down since the last tick
    void set(int k, bool d) {
        if (k < 0) return;
        if (d && !down[k]) hit[k] = true;
        down[k] = d;
    }
    void release() { for (bool& d : down) d = false; }
    void endTick() { for (bool& h : hit) h = false; }
};

// Bilinear scale into a letterboxed window-sized buffer.
inline void fitImage(const uint32_t* src, int sw, int sh, std::vector<uint32_t>& out, int dw, int dh) {
    if ((int)out.size() != dw * dh) out.assign((size_t)dw * dh, 0);
    float k = std::min(dw / (float)sw, dh / (float)sh);
    int w = std::max(1, (int)(sw * k)), h = std::max(1, (int)(sh * k)), ox = (dw - w) / 2, oy = (dh - h) / 2;
    // Whole pixels stay sharp; only a pixel that straddles two source pixels is blended.
    struct S { int a, b, t; };
    auto spans = [&](int n, int m) {
        std::vector<S> v((size_t)n);
        for (int i = 0; i < n; i++) {
            float p = i / k, q = (i + 1) / k;
            int a = std::min((int)p, m - 1), b = std::min((int)q, m - 1);
            v[i] = {a, b, a == b ? 0 : (int)std::clamp((q - b) * k * 256, 0.f, 256.f)};
        }
        return v;
    };
    static std::vector<S> xs, ys;
    static int cw = 0, ch = 0;
    if (cw != dw || ch != dh) { xs = spans(w, sw); ys = spans(h, sh); cw = dw; ch = dh; std::fill(out.begin(), out.end(), 0); }
    auto blend = [](uint32_t p, uint32_t q, int t) { return (((p & 0xff00ff) * (256 - t) + (q & 0xff00ff) * t) >> 8 & 0xff00ff) | (((p & 0xff00) * (256 - t) + (q & 0xff00) * t) >> 8 & 0xff00); };
    auto rows = [&](int y0, int y1) {
        for (int y = y0; y < y1; y++) {
            uint32_t* o = &out[(size_t)(y + oy) * dw + ox];
            if (y > y0 && !ys[y].t && !ys[y - 1].t && ys[y].a == ys[y - 1].a) { std::copy_n(o - dw, w, o); continue; }
            const uint32_t *a = src + (size_t)ys[y].a * sw, *b = src + (size_t)ys[y].b * sw;
            for (int x = 0; x < w; x++) {
                const S& q = xs[x];
                uint32_t c = q.t ? blend(a[q.a], a[q.b], q.t) : a[q.a];
                if (ys[y].t) c = blend(c, q.t ? blend(b[q.a], b[q.b], q.t) : b[q.a], ys[y].t);
                o[x] = c;
            }
        }
    };
    int n = std::clamp((int)std::thread::hardware_concurrency() / 2, 1, 4);
    std::vector<std::thread> t;
    for (int i = 1; i < n; i++) t.emplace_back(rows, h * i / n, h * (i + 1) / n);
    rows(0, h / n);
    for (auto& x : t) x.join();
}

const int RATE = 44100;
typedef std::function<void(int16_t*, int)> AudioFn;  // interleaved stereo, frame count

inline double now() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>

struct Platform {
    HWND wnd = nullptr;
    Input* in = nullptr;
    bool quit = false, full = false;
    int cw = 1280, ch = 720;
    WINDOWPLACEMENT place{};
    std::vector<uint32_t> buf;
    std::thread audio;
    std::atomic<bool> stop{false};

    static Platform*& self() { static Platform* p = nullptr; return p; }
    static int map(WPARAM k) {
        switch (k) {
        case VK_UP: case 'W': return K_UP;
        case VK_DOWN: case 'S': return K_DOWN;
        case VK_LEFT: case 'A': return K_LEFT;
        case VK_RIGHT: case 'D': return K_RIGHT;
        case 'J': case 'Z': return K_ATK;
        case 'K': case 'X': case VK_SPACE: return K_DASH;
        case 'L': case 'C': return K_BUB;
        case 'I': case 'V': return K_BOMB;
        case 'E': case VK_RETURN: return K_USE;
        case VK_ESCAPE: case 'P': return K_ESC;
        case 'R': return K_RESET;
        case VK_F11: return K_FULL;
        }
        return -1;
    }
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
        Platform* p = self();
        switch (m) {
        case WM_CLOSE: p->quit = true; return 0;
        case WM_SIZE: p->cw = LOWORD(l); p->ch = HIWORD(l); return 0;
        case WM_KEYDOWN: p->in->set(map(w), true); return 0;
        case WM_KEYUP: p->in->set(map(w), false); return 0;
        case WM_KILLFOCUS: p->in->release(); return 0;
        case WM_ERASEBKGND: return 1;
        }
        return DefWindowProcA(h, m, w, l);
    }
    bool open(const char* title, Input& input) {
        self() = this; in = &input;
        SetProcessDPIAware();
        timeBeginPeriod(1);
        WNDCLASSA c{};
        c.lpfnWndProc = proc; c.hInstance = GetModuleHandleA(nullptr);
        c.hCursor = LoadCursorA(nullptr, (LPCSTR)IDC_ARROW); c.lpszClassName = "mochi";
        RegisterClassA(&c);
        RECT r{0, 0, 1280, 720};
        AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
        wnd = CreateWindowA("mochi", title, WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                            r.right - r.left, r.bottom - r.top, nullptr, nullptr, c.hInstance, nullptr);
        return wnd != nullptr;
    }
    void poll() {
        MSG m;
        while (PeekMessageA(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageA(&m);
    }
    void fullscreen() {
        full = !full;
        if (full) {
            place.length = sizeof place;
            GetWindowPlacement(wnd, &place);
            MONITORINFO mi{}; mi.cbSize = sizeof mi;
            GetMonitorInfoA(MonitorFromWindow(wnd, MONITOR_DEFAULTTONEAREST), &mi);
            SetWindowLongA(wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
            SetWindowPos(wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                         mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED);
        } else {
            SetWindowLongA(wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
            SetWindowPlacement(wnd, &place);
            SetWindowPos(wnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        }
    }
    void present(const uint32_t* px, int w, int h) {
        if (cw < 1 || ch < 1) return;
        if (cw != w || ch != h) { fitImage(px, w, h, buf, cw, ch); px = buf.data(); w = cw; h = ch; }
        BITMAPINFO b{};
        b.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
        HDC dc = GetDC(wnd);
        SetDIBitsToDevice(dc, 0, 0, w, h, 0, 0, 0, h, px, &b, DIB_RGB_COLORS);
        ReleaseDC(wnd, dc);
    }
    void startAudio(AudioFn fn) {
        audio = std::thread([this, fn] {
            WAVEFORMATEX f{WAVE_FORMAT_PCM, 2, RATE, RATE * 4, 4, 16, 0};
            HWAVEOUT o;
            HANDLE ev = CreateEventA(nullptr, FALSE, FALSE, nullptr);
            if (waveOutOpen(&o, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return;
            const int N = 6, F = 512;
            static int16_t mem[N][F * 2];
            WAVEHDR h[N]{};
            for (int i = 0; i < N; i++) {
                h[i].lpData = (LPSTR)mem[i]; h[i].dwBufferLength = F * 4;
                waveOutPrepareHeader(o, &h[i], sizeof h[i]);
                h[i].dwFlags |= WHDR_DONE;
            }
            while (!stop) {
                for (auto& b : h) if (b.dwFlags & WHDR_DONE) { fn((int16_t*)b.lpData, F); waveOutWrite(o, &b, sizeof b); }
                WaitForSingleObject(ev, 20);
            }
            waveOutReset(o); waveOutClose(o);
        });
    }
    void close() {
        stop = true;
        if (audio.joinable()) audio.join();
    }
};

inline std::string saveDir() {
    const char* a = std::getenv("APPDATA");
    return a ? std::string(a) + "\\MochiMoonBell2" : ".";
}

#else
#include <csignal>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

struct Platform {
    Input* in = nullptr;
    bool quit = false, full = false;
    int cw = 1280, ch = 720, fd = -1, minKey = 8, perCode = 0, depth = 24;
    uint32_t root = 0, win = 0, gc = 0, wmDelete = 0, netState = 0, netFull = 0;
    std::vector<uint32_t> syms, buf;
    std::vector<uint8_t> inbuf, out;
    std::thread audio;
    std::atomic<bool> stop{false};

    void u8(int v) { out.push_back((uint8_t)v); }
    void u16(int v) { u8(v & 255); u8(v >> 8 & 255); }
    void u32(uint32_t v) { u16(v & 65535); u16(v >> 16); }
    void str(const std::string& s) { out.insert(out.end(), s.begin(), s.end()); while (out.size() % 4) u8(0); }
    bool sendAll(const void* d, size_t n) {
        const char* p = (const char*)d;
        while (n) {
            ssize_t k = ::send(fd, p, n, MSG_NOSIGNAL);
            if (k <= 0) { quit = true; return false; }
            p += k; n -= (size_t)k;
        }
        return true;
    }
    // Pads the request, writes its length field and sends it.
    void flush() {
        while (out.size() % 4) u8(0);
        out[2] = (uint8_t)(out.size() / 4); out[3] = (uint8_t)(out.size() / 1024);
        sendAll(out.data(), out.size());
        out.clear();
    }
    bool readAll(void* d, size_t n) {
        char* p = (char*)d;
        while (n) { ssize_t k = ::read(fd, p, n); if (k <= 0) return false; p += k; n -= (size_t)k; }
        return true;
    }
    static uint32_t get32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
    static uint32_t get16(const uint8_t* p) { return p[0] | p[1] << 8; }
    // Waits for a reply, skipping any events that arrive first.
    std::vector<uint8_t> reply() {
        for (;;) {
            std::vector<uint8_t> r(32);
            if (!readAll(r.data(), 32)) return {};
            if (r[0] == 0) return {};
            if (r[0] != 1) continue;
            size_t extra = get32(&r[4]) * 4;
            r.resize(32 + extra);
            if (extra && !readAll(&r[32], extra)) return {};
            return r;
        }
    }
    uint32_t atom(const std::string& n) {
        u8(16); u8(0); u16(0); u16((int)n.size()); u16(0); str(n); flush();
        auto r = reply();
        return r.size() >= 12 ? get32(&r[8]) : 0;
    }
    static std::string cookie(const std::string& dpy) {
        const char* x = std::getenv("XAUTHORITY");
        const char* h = std::getenv("HOME");
        std::string path = x ? x : std::string(h ? h : "") + "/.Xauthority", any;
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) return "";
        auto n16 = [&]() -> int { int a = std::fgetc(f), b = std::fgetc(f); return b == EOF ? -1 : a << 8 | b; };
        for (;;) {
            if (n16() < 0) break;
            std::string s[4];
            bool ok = true;
            for (auto& t : s) {
                int n = n16();
                if (n < 0) { ok = false; break; }
                t.resize((size_t)n);
                if (n && std::fread(&t[0], 1, (size_t)n, f) != (size_t)n) { ok = false; break; }
            }
            if (!ok) break;
            if (s[2] != "MIT-MAGIC-COOKIE-1") continue;
            if (s[1] == dpy) { std::fclose(f); return s[3]; }
            if (s[1].empty() || any.empty()) any = s[3];
        }
        std::fclose(f);
        return any;
    }
    bool dial() {
        const char* e = std::getenv("DISPLAY");
        std::string d = e ? e : ":0";
        size_t c = d.rfind(':');
        if (c == std::string::npos) return false;
        std::string host = d.substr(0, c), num = d.substr(c + 1, d.find('.', c) == std::string::npos ? std::string::npos : d.find('.', c) - c - 1);
        if (host.empty() || host == "unix") {
            std::string path = "/tmp/.X11-unix/X" + num;
            for (int abs = 0; abs < 2; abs++) {
                fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
                sockaddr_un a{};
                a.sun_family = AF_UNIX;
                std::strncpy(a.sun_path + abs, path.c_str(), sizeof a.sun_path - 2);
                socklen_t n = (socklen_t)(offsetof(sockaddr_un, sun_path) + path.size() + 1);
                if (::connect(fd, (sockaddr*)&a, n) == 0) break;
                ::close(fd); fd = -1;
            }
        } else {
            addrinfo hint{}, *r = nullptr;
            hint.ai_socktype = SOCK_STREAM;
            if (::getaddrinfo(host.c_str(), std::to_string(6000 + std::atoi(num.c_str())).c_str(), &hint, &r)) return false;
            for (auto* p = r; p; p = p->ai_next) {
                fd = ::socket(p->ai_family, p->ai_socktype | SOCK_CLOEXEC, p->ai_protocol);
                if (fd >= 0 && ::connect(fd, p->ai_addr, p->ai_addrlen) == 0) break;
                if (fd >= 0) ::close(fd);
                fd = -1;
            }
            ::freeaddrinfo(r);
        }
        if (fd < 0) return false;
        std::string key = cookie(num), name = key.empty() ? "" : "MIT-MAGIC-COOKIE-1";
        u8('l'); u8(0); u16(11); u16(0); u16((int)name.size()); u16((int)key.size()); u16(0); str(name); str(key);
        sendAll(out.data(), out.size()); out.clear();
        uint8_t h[8];
        if (!readAll(h, 8)) return false;
        std::vector<uint8_t> b(get16(h + 6) * 4);
        if (!readAll(b.data(), b.size())) return false;
        if (h[0] != 1) { std::fprintf(stderr, "X server refused the connection: %.*s\n", h[1], (char*)b.data()); return false; }
        uint32_t base = get32(&b[4]);
        size_t s = 32 + (get16(&b[16]) + 3) / 4 * 4 + b[21] * 8u;
        minKey = b[26];
        int maxKey = b[27];
        root = get32(&b[s]); depth = b[s + 38];
        if (depth != 24 && depth != 32) { std::fprintf(stderr, "Need a 24-bit X display.\n"); return false; }
        win = base | 1; gc = base | 2;
        u8(101); u8(0); u16(0); u8(minKey); u8(maxKey - minKey + 1); u16(0); flush();
        auto r = reply();
        if (r.empty()) return false;
        perCode = r[1];
        for (size_t i = 32; i + 4 <= r.size(); i += 4) syms.push_back(get32(&r[i]));
        return true;
    }
    void prop(uint32_t name, uint32_t type, int fmt, const void* d, size_t n) {
        u8(18); u8(0); u16(0); u32(win); u32(name); u32(type); u8(fmt); u8(0); u16(0); u32((uint32_t)n);
        str(std::string((const char*)d, n * (size_t)fmt / 8)); flush();
    }
    bool open(const char* title, Input& input) {
        in = &input;
        std::signal(SIGPIPE, SIG_IGN);
        if (!dial()) { std::fprintf(stderr, "Cannot open an X11 display. Is DISPLAY set?\n"); return false; }
        u8(1); u8(0); u16(0); u32(win); u32(root); u16(80); u16(60); u16(cw); u16(ch); u16(0); u16(1); u32(0);
        u32(0x802); u32(0); u32(1 | 2 | 0x8000 | 0x20000 | 0x200000); flush();
        u8(55); u8(0); u16(0); u32(gc); u32(win); u32(0); flush();
        prop(39, 31, 8, title, std::strlen(title));
        wmDelete = atom("WM_DELETE_WINDOW");
        uint32_t protocols = atom("WM_PROTOCOLS");
        netState = atom("_NET_WM_STATE"); netFull = atom("_NET_WM_STATE_FULLSCREEN");
        prop(protocols, 4, 32, &wmDelete, 1);
        u8(8); u8(0); u16(0); u32(win); flush();
        return !quit;
    }
    int map(int code) const {
        for (int i = 0; i < std::min(perCode, 2); i++) {
            size_t at = (size_t)(code - minKey) * perCode + i;
            if (at >= syms.size()) return -1;
            switch (syms[at]) {
            case 0xff52: case 'w': return K_UP;
            case 0xff54: case 's': return K_DOWN;
            case 0xff51: case 'a': return K_LEFT;
            case 0xff53: case 'd': return K_RIGHT;
            case 'j': case 'z': return K_ATK;
            case 'k': case 'x': case ' ': return K_DASH;
            case 'l': case 'c': return K_BUB;
            case 'i': case 'v': return K_BOMB;
            case 'e': case 0xff0d: return K_USE;
            case 0xff1b: case 'p': return K_ESC;
            case 'r': return K_RESET;
            case 0xffc8: return K_FULL;
            }
        }
        return -1;
    }
    void poll() {
        pollfd p{fd, POLLIN, 0};
        while (::poll(&p, 1, 0) > 0) {
            uint8_t t[4096];
            ssize_t n = ::read(fd, t, sizeof t);
            if (n <= 0) { quit = true; return; }
            inbuf.insert(inbuf.end(), t, t + n);
        }
        size_t at = 0;
        while (inbuf.size() - at >= 32) {
            const uint8_t* e = &inbuf[at];
            size_t size = 32;
            if (e[0] == 1) size += get32(e + 4) * 4;
            if (inbuf.size() - at < size) break;
            switch (e[0] & 127) {
            case 2: in->set(map(e[1]), true); break;
            case 3: {
                // Auto-repeat sends release and press with the same time stamp.
                const uint8_t* q = e + 32;
                bool repeat = inbuf.size() - at >= 64 && (q[0] & 127) == 2 && q[1] == e[1] && get32(q + 4) == get32(e + 4);
                if (repeat) size += 32; else in->set(map(e[1]), false);
                break;
            }
            case 10: in->release(); break;
            case 22: cw = (int)get16(e + 20); ch = (int)get16(e + 22); break;
            case 33: if (get32(e + 12) == wmDelete) quit = true; break;
            }
            at += size;
        }
        inbuf.erase(inbuf.begin(), inbuf.begin() + (long)at);
    }
    void fullscreen() {
        full = !full;
        u8(25); u8(0); u16(0); u32(root); u32(0x180000);
        u8(33); u8(32); u16(0); u32(win); u32(netState); u32(full); u32(netFull); u32(0); u32(1); u32(0);
        flush();
    }
    void present(const uint32_t* px, int w, int h) {
        if (cw < 1 || ch < 1 || quit) return;
        if (cw != w || ch != h) { fitImage(px, w, h, buf, cw, ch); px = buf.data(); w = cw; h = ch; }
        int strip = std::max(1, 64000 / w);  // a request holds at most 65535 words
        for (int y = 0; y < h && !quit; y += strip) {
            int n = std::min(strip, h - y);
            uint32_t words = 6 + (uint32_t)(n * w);
            u8(72); u8(2); u16((int)words); u32(win); u32(gc); u16(w); u16(n); u16(0); u16(y); u8(0); u8(depth); u16(0);
            sendAll(out.data(), out.size()); out.clear();
            sendAll(px + (size_t)y * w, (size_t)n * w * 4);
        }
    }
    void startAudio(AudioFn fn) {
        audio = std::thread([this, fn] {
            FILE* f = ::popen("if command -v pacat >/dev/null; then exec pacat --raw --format=s16le --rate=44100 --channels=2 --latency-msec=50; "
                              "elif command -v pw-cat >/dev/null; then exec pw-cat -p --format s16 --rate 44100 --channels 2 --latency 50ms -; "
                              "elif command -v aplay >/dev/null; then exec aplay -q -t raw -f S16_LE -r 44100 -c 2 -B 60000; fi 2>/dev/null", "w");
            if (!f) return;
#ifdef F_SETPIPE_SZ
            ::fcntl(fileno(f), F_SETPIPE_SZ, 4096);
#endif
            int16_t b[512 * 2];
            while (!stop) {
                fn(b, 512);
                const char* p = (const char*)b;
                size_t n = sizeof b;
                while (n && !stop) { ssize_t k = ::write(fileno(f), p, n); if (k <= 0) { ::pclose(f); return; } p += k; n -= (size_t)k; }
            }
            ::pclose(f);
        });
    }
    void close() {
        stop = true;
        if (audio.joinable()) audio.join();
        if (fd >= 0) ::close(fd);
    }
};

inline std::string saveDir() {
    if (const char* x = std::getenv("XDG_DATA_HOME")) return std::string(x) + "/mochi-moon-bell-2";
    const char* h = std::getenv("HOME");
    return h ? std::string(h) + "/.local/share/mochi-moon-bell-2" : ".";
}
#endif
