// pack.cpp - baut aus game.exe + stub.exe die fertige, exakt 65536 Byte grosse EXE.
// Aufruf: pack game.exe stub.exe out.exe masks.txt - boot.exe [-opt N]
#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>
#include <algorithm>
#include "cm.h"
#include "filter.h"
#include "boot.h"
using std::vector; using std::string;
static const u32 TARGET = 65536;

static vector<u8> load(const char *f) {
    vector<u8> v; FILE *h = fopen(f, "rb"); if (!h) { printf("fehlt: %s\n", f); exit(1); }
    fseek(h, 0, SEEK_END); v.resize(ftell(h)); fseek(h, 0, SEEK_SET); fread(v.data(), 1, v.size(), h); fclose(h); return v;
}
struct PE {
    vector<u8> f; IMAGE_NT_HEADERS64 *nt; IMAGE_SECTION_HEADER *sh;
    PE(const char *n) : f(load(n)) { nt = (IMAGE_NT_HEADERS64 *)(f.data() + ((IMAGE_DOS_HEADER *)f.data())->e_lfanew); sh = IMAGE_FIRST_SECTION(nt); }
};

static u32 compress(const vector<u8> &data, const Params &par, vector<u8> *out) {
    CM *cm = (CM *)VirtualAlloc(0, sizeof(CM), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    vector<u8> buf(data.size() + 16);
    cm->init(&par, buf.data());
    u32 x1 = 0, x2 = ~0u, n = 0;
    auto put = [&](u8 c) { n++; if (out) out->push_back(c); };
    for (u32 i = 0; i < data.size(); i++) for (int b = 7; b >= 0; b--) {
        u32 y = data[i] >> b & 1;
        u32 p = (u32)(cm->predict() * 65536.f);
        if (p < 1) p = 1; if (p > 65535) p = 65535;
        u32 xm = x1 + (u32)(((u64)(x2 - x1) * p) >> 16);
        if (y) x2 = xm; else x1 = xm + 1;
        while (!((x1 ^ x2) >> 24)) { put(x2 >> 24); x1 <<= 8; x2 = x2 << 8 | 255; }
        cm->update(y);
    }
    put(x1 >> 24); put(255); put(255); put(255);
    VirtualFree(cm, 0, MEM_RELEASE);
    return n;
}

static vector<u8> bootPack(const vector<u8> &in) {
    vector<u8> d(16), out; d.insert(d.end(), in.begin(), in.end()); float *t = (float *)calloc(9 << 20, 1), *s[4]; u32 x1 = 0, x2 = ~0u;
    for (size_t i = 16; i < d.size(); i++) { u32 c = 1; for (int k = 7; k >= 0; k--) { u32 y = d[i] >> k & 1, xm = x1 + (u32)(((u64)(x2 - x1) * bootPredict(t, &d[i], c, s)) >> 16); if (y) x2 = xm; else x1 = xm + 1; while (!((x1 ^ x2) >> 24)) { out.push_back(x2 >> 24); x1 <<= 8; x2 = x2 << 8 | 255; } bootUpdate(s, y); c = c * 2 + y; } }
    out.push_back(x1 >> 24); for (int i = 0; i < 3; i++) out.push_back(255); free(t); return out;
}
static void textOf(PE &st, vector<u8> &blob, u32 &entry) {
    for (int i = 0; i < st.nt->FileHeader.NumberOfSections; i++) if (!memcmp(st.sh[i].Name, ".text", 5)) {
        auto &s = st.sh[i]; blob.assign(st.f.data() + s.PointerToRawData, st.f.data() + s.PointerToRawData + std::min<u32>(s.Misc.VirtualSize, s.SizeOfRawData));
        blob.resize(s.Misc.VirtualSize); entry = st.nt->OptionalHeader.AddressOfEntryPoint - s.VirtualAddress;
    }
}
static size_t findMagic(vector<u8> &b, u32 m) { for (size_t p = 0; p + 4 < b.size(); p += 4) if (*(u32 *)&b[p] == m) return p; printf("Magie %x fehlt\n", m); exit(1); }

static void saveMasks(const char *f, const Params &p) {
    FILE *h = fopen(f, "w"); fprintf(h, "%u %u %g\n", p.nctx, p.limit, p.lr);
    for (int s = 0; s < 2; s++) { for (u32 i = 0; i < p.nctx; i++) fprintf(h, "%x ", p.mask[s][i]); fprintf(h, "\n"); }
    fclose(h);
}

int main(int argc, char **argv) {
    setvbuf(stdout, 0, _IONBF, 0);
    if (argc < 7) return 1;
    PE g(argv[1]), st(argv[2]);
    int opt = 0; for (int i = 7; i < argc; i++) if (!strcmp(argv[i], "-opt")) opt = atoi(argv[i + 1]);
    const u32 O = 0x1000;                        // Abbild beginnt bei RVA 0x1000
    u32 rawEnd = 0, imgEnd = 0, textEnd = 0; int rs = -1;
    vector<u8> img(16 << 20);
    for (int i = 0; i < g.nt->FileHeader.NumberOfSections; i++) {
        auto &s = g.sh[i]; string nm((char *)s.Name, strnlen((char *)s.Name, 8));
        printf("  %-8s rva %6x vsize %8x raw %6x\n", nm.c_str(), s.VirtualAddress, s.Misc.VirtualSize, s.SizeOfRawData);
        if (nm == ".rsrc") { rs = i; continue; }
        if (nm == ".pdata") continue;
        u32 n = std::min<u32>(s.SizeOfRawData, s.Misc.VirtualSize);
        memcpy(&img[s.VirtualAddress], g.f.data() + s.PointerToRawData, n);
        while (n && !img[s.VirtualAddress + n - 1]) n--;
        if (n) rawEnd = std::max<u32>(rawEnd, s.VirtualAddress + n);
        imgEnd = std::max<u32>(imgEnd, s.VirtualAddress + s.Misc.VirtualSize);
        if (nm == ".text") textEnd = s.VirtualAddress + s.Misc.VirtualSize;
    }
    // Unwind-Infos entfernen (werden nicht registriert)
    auto &dir = g.nt->OptionalHeader.DataDirectory;
    if (dir[3].Size) for (int i = 0; i < g.nt->FileHeader.NumberOfSections; i++) if (!memcmp(g.sh[i].Name, ".pdata", 6)) {
        auto *rf = (IMAGE_RUNTIME_FUNCTION_ENTRY *)(g.f.data() + g.sh[i].PointerToRawData);
        for (u32 k = 0; k < dir[3].Size / 12; k++) {
            u8 *u = &img[rf[k].UnwindData]; u32 len = 4 + ((u[2] + 1) & ~1) * 2;
            if (u[0] >> 3 & 4) len += 12; else if (u[0] >> 3 & 3) len += 4;
            memset(u, 0, len);
        }
    }
    // Importe in kompakte Liste umwandeln
    vector<u8> imp; u32 impAt = dir[1].VirtualAddress, impMax = 0; int nf = 0;
    auto *d = (IMAGE_IMPORT_DESCRIPTOR *)&img[impAt];
    vector<std::pair<u32, u32>> kill = { {impAt, dir[1].Size} };
    for (; d->Name; d++) {
        const char *dn = (char *)&img[d->Name]; u32 ofs = d->FirstThunk - O;
        imp.insert(imp.end(), (u8 *)&ofs, (u8 *)&ofs + 4); imp.insert(imp.end(), dn, dn + strlen(dn) + 1);
        kill.push_back({ d->Name, (u32)strlen(dn) + 1 });
        u32 k = 0; u64 *t = (u64 *)&img[d->OriginalFirstThunk], *ia = (u64 *)&img[d->FirstThunk];
        for (; t[k]; k++) {
            if (t[k] >> 63) { printf("Ordinal-Import nicht unterstuetzt\n"); return 1; }
            const char *fn = (char *)&img[(u32)t[k] + 2]; imp.insert(imp.end(), fn, fn + strlen(fn) + 1);
            kill.push_back({ (u32)t[k], (u32)strlen(fn) + 3 }); ia[k] = 0; nf++;
        }
        kill.push_back({ d->OriginalFirstThunk, k * 8 + 8 });
        imp.push_back(0);
    }
    for (int i = 0; i < 4; i++) imp.push_back(0);
    for (auto &k : kill) { memset(&img[k.first], 0, k.second); impMax = std::max<u32>(impMax, k.first + k.second); }
    if (impAt + imp.size() > impMax) { printf("Importliste passt nicht\n"); return 1; }
    memcpy(&img[impAt], imp.data(), imp.size());

    vector<u8> data(img.begin() + O, img.begin() + rawEnd);
    Params par = {};
    par.magic0 = 0x4B434150; par.magic1 = 0x34364B21;
    par.segEnd[0] = par.codeEnd = textEnd - O; par.segEnd[1] = (u32)data.size();
    par.importOfs = impAt - O; par.entryOfs = g.nt->OptionalHeader.AddressOfEntryPoint - O;
    par.textSize = textEnd - O; par.imgSize = imgEnd - O;
    filterCode(data.data(), par.codeEnd, 0);

    if (FILE *h = fopen("payload.raw", "wb")) { u32 c = par.codeEnd; fwrite(&c, 4, 1, h); fwrite(data.data(), 1, data.size(), h); fclose(h); }
    par.nctx = 16; par.limit = 250; par.lr = .012f;
    static const u16 def[2][16] = {
        { 0, 1, 3, 7, 0xF, 0x1F, 0x3F, 2, 6, 5, 0xE, 0xD, 0x1C, 0x18, 0x30, 9 },
        { 0, 1, 3, 7, 0xF, 0x1F, 0x3F, 0x100, 0x101, 0x500, 6, 2, 0x20C, 0x288, 0x18, 0xFF } };
    memcpy(par.mask[0], def[0], 32); memcpy(par.mask[1], def[1], 32);
    if (FILE *h = fopen(argv[4], "r")) {
        fscanf(h, "%u %u %g", &par.nctx, &par.limit, &par.lr);
        for (int s = 0; s < 2; s++) for (u32 i = 0; i < par.nctx; i++) { u32 v; fscanf(h, "%x", &v); par.mask[s][i] = (u16)v; }
        fclose(h);
    }
    u32 best = compress(data, par, 0);
    {
        Params q = par; q.segEnd[1] = q.segEnd[0]; vector<u8> code(data.begin(), data.begin() + par.segEnd[0]);
        printf("unkomprimiert: Code %u, Daten %u, Importe %d; komprimiert %u (Code %u)\n", par.segEnd[0], (u32)data.size() - par.segEnd[0], nf, best, compress(code, q, 0));
    }
    if (opt) {  // paralleler Zufalls-Bergsteiger ueber Masken und Lernparameter
        std::atomic<int> it{0}; std::mutex mx; vector<std::thread> th; u32 T = std::max<u32>(1u, std::thread::hardware_concurrency() - 2);
        for (u32 t = 0; t < T; t++) th.emplace_back([&, t] {
            u32 r = 12345 + t * 7919 + GetTickCount(); auto rnd = [&](u32 n) { r = r * 1664525 + 1013904223; return (r >> 8) % n; };
            while (it++ < opt) {
                Params q; { std::lock_guard<std::mutex> l(mx); q = par; }
                int nmut = 1 + (rnd(4) == 0);
                for (int m = 0; m < nmut; m++) {
                    int s = rnd(2), i = rnd(q.nctx), k = rnd(20);
                    if (k == 0) q.lr *= rnd(2) ? 1.2f : .83f;
                    else if (k == 1) q.limit = std::min<u32>(1000u, std::max<u32>(20u, q.limit * (rnd(2) ? 5 : 3) / 4));
                    else if (k == 2 && q.nctx < MAXC) { q.mask[0][q.nctx] = (u16)rnd(256); q.mask[1][q.nctx] = (u16)rnd(256); q.nctx++; }
                    else if (k < 6) std::swap(q.mask[s][i], q.mask[s][rnd(q.nctx)]);
                    else if (k < 14) q.mask[s][i] ^= 1 << rnd(rnd(3) ? 6 : 11);
                    else q.mask[s][i] = (u16)(rnd(256) & (rnd(2) ? 255 : rnd(256)));
                }
                u32 n = compress(data, q, 0);
                std::lock_guard<std::mutex> l(mx);
                if (n < best) { best = n; par = q; printf("  [%d] %u\n", (int)it, n); fflush(stdout); saveMasks(argv[4], par); }
            }
        });
        for (auto &t : th) t.join();
    }
    vector<u8> pay; compress(data, par, &pay);

    // Vorstufe (boot) und Entpacker (stub) holen
    vector<u8> blob, stub; u32 stubEntry = 0, e2 = 0; PE bt(argv[6]); textOf(bt, blob, stubEntry); textOf(st, stub, e2);
    size_t po = findMagic(stub, par.magic0), bo = findMagic(blob, 0x544F4F42);

    const u64 BASE = g.nt->OptionalHeader.ImageBase;
    auto al = [](u32 v, u32 a) { return (v + a - 1) & ~(a - 1); };
    u32 tva = al(imgEnd, 0x1000);
    while (blob.size() & 7) blob.push_back(0);
    // Importtabelle fuer kernel32
    const char *fn[] = { "LoadLibraryA", "GetProcAddress", "VirtualAlloc", "VirtualProtect", "VirtualFree" };
    u32 idOfs = (u32)blob.size(); blob.resize(idOfs + 40 + 48 + 2);
    u32 iatOfs = idOfs + 40, nOfs = (u32)blob.size(); (void)nOfs;
    for (int i = 0; i < 5; i++) { u64 v = tva + blob.size() - 2; memcpy(&blob[iatOfs + i * 8], &v, 8); blob.insert(blob.end(), fn[i], fn[i] + strlen(fn[i]) + 1); blob.push_back(0); blob.push_back(0); }
    u32 dllOfs = (u32)blob.size() - 2; blob.resize(dllOfs); { const char *k = "KERNEL32.dll"; blob.insert(blob.end(), k, k + 13); }
    IMAGE_IMPORT_DESCRIPTOR id = {}; id.Name = tva + dllOfs; id.FirstThunk = tva + iatOfs; id.OriginalFirstThunk = 0;
    memcpy(&blob[idOfs], &id, sizeof id);
    u32 payOfs = (u32)blob.size();
    par.dst = BASE + O; par.iat = BASE + tva + iatOfs; par.src = BASE + tva + payOfs;
    memcpy(&stub[po], &par, sizeof par); while (!stub.back()) stub.pop_back();
    blob.insert(blob.end(), pay.begin(), pay.end());
    vector<u8> cs2 = bootPack(stub); struct { u32 m, len; u64 iat, src; } bp = { e2, (u32)stub.size(), par.iat, BASE + tva + blob.size() }; memcpy(&blob[bo], &bp, sizeof bp);
    printf("Vorstufe %u, Entpacker %u -> %u\n", payOfs, (u32)stub.size(), (u32)cs2.size()); blob.insert(blob.end(), cs2.begin(), cs2.end());

    // Ressourcen umziehen
    vector<u8> rsrc; u32 rva = 0;
    if (rs >= 0) { auto &s = g.sh[rs]; rva = s.VirtualAddress; rsrc.assign(g.f.data() + s.PointerToRawData, g.f.data() + s.PointerToRawData + s.Misc.VirtualSize); }
    u32 rsz = al((u32)rsrc.size(), 512);
    u32 used = 512 + (u32)blob.size() + rsz;
    printf("Code zum Entpacken %u, Nutzdaten %u, Ressourcen %u, Kopf 512 -> %u Byte (frei: %d)\n", (u32)(blob.size() - pay.size()), (u32)pay.size(), rsz, used, (int)TARGET - (int)used);
    bool over = used > TARGET;
    u32 tsz = over ? al((u32)blob.size(), 512) : TARGET - 512 - rsz;
    u32 pad = tsz - (u32)blob.size();
    blob.resize(tsz);
    u32 rva2 = al(tva + tsz, 0x1000);
    if (rs >= 0) {
        std::vector<u32> todo = { 0 };
        while (!todo.empty()) {
            u32 o = todo.back(); todo.pop_back();
            auto *rd = (IMAGE_RESOURCE_DIRECTORY *)&rsrc[o]; auto *e = (IMAGE_RESOURCE_DIRECTORY_ENTRY *)(rd + 1);
            for (int i = 0; i < rd->NumberOfIdEntries + rd->NumberOfNamedEntries; i++)
                if (e[i].DataIsDirectory) todo.push_back(e[i].OffsetToDirectory);
                else ((IMAGE_RESOURCE_DATA_ENTRY *)&rsrc[e[i].OffsetToData])->OffsetToData += rva2 - rva;
        }
    }
    rsrc.resize(rsz);

    vector<u8> out(512);
    auto *dos = (IMAGE_DOS_HEADER *)out.data(); dos->e_magic = 0x5A4D; dos->e_lfanew = 0x40;
    auto *nt = (IMAGE_NT_HEADERS64 *)(out.data() + 0x40); nt->Signature = 0x4550;
    auto &fh = nt->FileHeader; fh.Machine = 0x8664; fh.NumberOfSections = rs >= 0 ? 3 : 2; fh.SizeOfOptionalHeader = 240; fh.Characteristics = 0x23;
    fh.TimeDateStamp = g.nt->FileHeader.TimeDateStamp;
    auto &oh = nt->OptionalHeader; oh.Magic = 0x20B; oh.MajorLinkerVersion = 14; oh.SizeOfCode = tsz; oh.SizeOfUninitializedData = tva - O; oh.SizeOfInitializedData = rsz;
    oh.AddressOfEntryPoint = tva + stubEntry; oh.BaseOfCode = tva; oh.ImageBase = BASE; oh.SectionAlignment = 0x1000; oh.FileAlignment = 512;
    oh.MajorOperatingSystemVersion = 6; oh.MajorSubsystemVersion = 6; oh.SizeOfImage = al(rva2 + (rs >= 0 ? rsz : 0), 0x1000); oh.SizeOfHeaders = 512;
    oh.Subsystem = 2; oh.DllCharacteristics = 0x8100; oh.SizeOfStackReserve = 1 << 21; oh.SizeOfStackCommit = 1 << 18; oh.SizeOfHeapReserve = 1 << 20; oh.SizeOfHeapCommit = 4096;
    oh.NumberOfRvaAndSizes = 16; oh.DataDirectory[1] = { tva + idOfs, 40 }; oh.DataDirectory[12] = { tva + iatOfs, 48 };
    if (rs >= 0) oh.DataDirectory[2] = { rva2, g.sh[rs].Misc.VirtualSize };
    auto *sh = IMAGE_FIRST_SECTION(nt);
    memcpy(sh[0].Name, ".hadal", 6); sh[0].Misc.VirtualSize = tva - O; sh[0].VirtualAddress = O; sh[0].Characteristics = 0xC0000080;
    memcpy(sh[1].Name, ".text", 5); sh[1].Misc.VirtualSize = tsz; sh[1].VirtualAddress = tva; sh[1].SizeOfRawData = tsz; sh[1].PointerToRawData = 512; sh[1].Characteristics = 0x60000020;
    if (rs >= 0) { memcpy(sh[2].Name, ".rsrc", 5); sh[2].Misc.VirtualSize = g.sh[rs].Misc.VirtualSize; sh[2].VirtualAddress = rva2; sh[2].SizeOfRawData = rsz; sh[2].PointerToRawData = 512 + tsz; sh[2].Characteristics = 0x40000040; }
    u32 co = (u32)((u8 *)&oh.CheckSum - out.data()); u64 cs = 0;
    out.insert(out.end(), blob.begin(), blob.end()); out.insert(out.end(), rsrc.begin(), rsrc.end());
    // PE-Pruefsumme
    for (size_t i = 0; i < out.size(); i += 2) { cs += *(u16 *)&out[i]; cs = (cs & 0xFFFF) + (cs >> 16); }
    cs = (cs & 0xFFFF) + (cs >> 16); *(u32 *)&out[co] = (u32)(cs + out.size());
    FILE *h = fopen(argv[3], "wb"); if (!h) { printf("kann %s nicht schreiben\n", argv[3]); return 1; }
    fwrite(out.data(), 1, out.size(), h); fclose(h);
    printf("%s: %zu Byte%s, Fuellbytes %u\n", argv[3], out.size(), over ? "  *** ZU GROSS ***" : "", pad);
    return over ? 2 : 0;
}
