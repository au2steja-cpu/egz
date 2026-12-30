// Zodziu dazniai, cross-reference lentele ir URL paieska (std::string + std::map / std::set)
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

struct ZodzioInfo {
    std::size_t kiekis = 0;
    std::set<std::size_t> eilutes;   // unikalus ir surikiuoti eiluciu numeriai
};

using Zodynas = std::map<std::string, ZodzioInfo>;
using UrlSarasas = std::map<std::string, std::set<std::size_t>>;

std::u32string dekoduoti(const std::string& s) {
    std::u32string r;
    for (std::size_t i = 0; i < s.size();) {
        unsigned char b = s[i];
        int n = b < 0x80 ? 1 : (b >> 5) == 6 ? 2 : (b >> 4) == 14 ? 3 : (b >> 3) == 30 ? 4 : 1;
        char32_t c = n == 1 ? b : b & (0xFF >> (n + 1));
        for (int k = 1; k < n && i + k < s.size(); ++k) c = (c << 6) | (s[i + k] & 0x3F);
        r += c;
        i += n;
    }
    return r;
}

std::string koduoti(const std::u32string& s) {
    std::string r;
    for (char32_t c : s) {
        if (c < 0x80) {
            r += static_cast<char>(c);
        }
        else if (c < 0x800) {
            r += static_cast<char>(0xC0 | (c >> 6));
            r += static_cast<char>(0x80 | (c & 0x3F));
        }
        else if (c < 0x10000) {
            r += static_cast<char>(0xE0 | (c >> 12));
            r += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            r += static_cast<char>(0x80 | (c & 0x3F));
        }
        else {
            r += static_cast<char>(0xF0 | (c >> 18));
            r += static_cast<char>(0x80 | ((c >> 12) & 0x3F));
            r += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
            r += static_cast<char>(0x80 | (c & 0x3F));
        }
    }
    return r;
}

bool arRaide(char32_t c) {
    return (c >= U'a' && c <= U'z') || (c >= U'A' && c <= U'Z') ||
        (c >= 0xC0 && c <= 0x24F && c != 0xD7 && c != 0xF7) ||
        (c >= 0x370 && c <= 0x4FF);
}

bool arRaideArbaSkaitmuo(char32_t c) { return arRaide(c) || (c >= U'0' && c <= U'9'); }

char32_t mazoji(char32_t c) {
    if (c >= U'A' && c <= U'Z') return c + 32;
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;
    if (((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) && c % 2 == 0) return c + 1;
    if (((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) && c % 2 == 1) return c + 1;
    if (c >= 0x410 && c <= 0x42F) return c + 32;
    return c;
}

std::u32string mazosios(std::u32string s) {
    std::transform(s.begin(), s.end(), s.begin(), mazoji);
    return s;
}

// --- URL ---
std::set<std::string> nuskaitytiTld(const std::string& failas) {
    std::set<std::string> tld = { "lt", "lv", "ee", "pl", "de", "uk", "eu", "us", "fr", "it", "es",
        "se", "no", "fi", "dk", "nl", "ru", "ua", "ch", "at", "be", "cz", "ie", "jp", "cn", "in",
        "com", "org", "net", "edu", "gov", "int", "info", "biz", "io", "ai", "co", "me", "tv",
        "xyz", "app", "dev", "online", "site", "shop", "tech" };
    std::ifstream f(failas);   // neprivalomas pilnas IANA sarasas
    std::string eil;
    while (std::getline(f, eil)) {
        if (eil.empty() || eil[0] == '#') continue;
        if (eil.back() == '\r') eil.pop_back();
        tld.insert(koduoti(mazosios(dekoduoti(eil))));
    }
    return tld;
}

bool arSkirtukas(char32_t c) {
    static const std::u32string skirtukai = U" \t\r\n\"<>()[]{}|\u00A0\u00AB\u00BB\u2013\u2014\u201C\u201D\u201E";
    return skirtukai.find(c) != std::u32string::npos;
}

bool arUrl(const std::u32string& zetonas, const std::set<std::string>& tld) {
    std::u32string s = mazosios(zetonas);
    bool suSchema = false;
    for (const std::u32string schema : { U"https://", U"http://", U"ftp://" }) {
        if (s.compare(0, schema.size(), schema) == 0) {
            s.erase(0, schema.size());
            suSchema = true;
            break;
        }
    }
    std::u32string host = s.substr(0, s.find_first_of(U"/?#"));
    host = host.substr(0, host.find(U':'));                 // nuimamas prievadas
    if (host.empty() || host.find(U'@') != std::u32string::npos) return false;  // el. pastas

    std::size_t pradzia = 0, daliuKiekis = 0;
    std::u32string dalis;
    while (pradzia <= host.size()) {
        std::size_t taskas = host.find(U'.', pradzia);
        if (taskas == std::u32string::npos) taskas = host.size();
        dalis = host.substr(pradzia, taskas - pradzia);
        if (dalis.empty()) return false;
        for (char32_t c : dalis)
            if (!arRaideArbaSkaitmuo(c) && c != U'-') return false;
        ++daliuKiekis;
        pradzia = taskas + 1;
    }
    if (daliuKiekis < 2) return false;
    return suSchema || tld.count(koduoti(dalis)) > 0;
}

// --- Analize ---
void pridetiZodzius(const std::u32string& z, std::size_t nr, Zodynas& zodynas) {
    std::u32string zodis;
    bool turiRaide = false;
    auto baigti = [&] {
        if (turiRaide) {                       // vien skaiciai nera zodziai
            auto& info = zodynas[koduoti(zodis)];
            ++info.kiekis;
            info.eilutes.insert(nr);
        }
        zodis.clear();
        turiRaide = false;
        };
    for (std::size_t i = 0; i < z.size(); ++i) {
        char32_t c = z[i];
        bool jungtis = (c == U'-' || c == U'\'' || c == 0x2019) && !zodis.empty() &&
            i + 1 < z.size() && arRaide(z[i + 1]);
        if (arRaideArbaSkaitmuo(c) || jungtis) {
            zodis += mazoji(c);
            turiRaide = turiRaide || arRaide(c);
        }
        else {
            baigti();
        }
    }
    baigti();
}

void apdorotiEilute(const std::u32string& eil, std::size_t nr, const std::set<std::string>& tld,
    Zodynas& zodynas, UrlSarasas& urlai) {
    std::u32string zetonas;
    auto baigti = [&] {
        const std::u32string skyryba = U".,;:!?'\u2018\u2019\u2026-";
        std::size_t a = zetonas.find_first_not_of(skyryba);
        if (a != std::u32string::npos) {
            std::size_t b = zetonas.find_last_not_of(skyryba);
            std::u32string svarus = zetonas.substr(a, b - a + 1);
            if (arUrl(svarus, tld)) urlai[koduoti(svarus)].insert(nr);  // URL nelaikomas zodziu
            else pridetiZodzius(svarus, nr, zodynas);
        }
        zetonas.clear();
        };
    for (char32_t c : eil) {
        if (arSkirtukas(c)) baigti();
        else zetonas += c;
    }
    baigti();
}

// --- Isvedimas ---
// std::setw skaiciuoja baitus, todel lietuviskoms raidems lygiuojame patys
std::string lygiuoti(const std::string& s, std::size_t plotis) {
    std::size_t ilgis = dekoduoti(s).size();
    return s + std::string(ilgis < plotis ? plotis - ilgis : 1, ' ');
}

std::string sujungti(const std::set<std::size_t>& skaiciai) {
    std::string r;
    for (auto n : skaiciai) r += (r.empty() ? "" : ", ") + std::to_string(n);
    return r;
}

bool isvesti(const Zodynas& zodynas, const UrlSarasas& urlai) {
    std::ofstream daznis("zodziai.txt"), lentele("cross_reference.txt"), nuorodos("urlai.txt");
    if (!daznis || !lentele || !nuorodos) return false;

    daznis << lygiuoti("Zodis", 30) << "Kiekis\n" << std::string(36, '-') << '\n';
    lentele << lygiuoti("Zodis", 30) << "Eilutes\n" << std::string(60, '-') << '\n';
    for (const auto& [zodis, info] : zodynas) {
        if (info.kiekis < 2) continue;
        daznis << lygiuoti(zodis, 30) << info.kiekis << '\n';
        lentele << lygiuoti(zodis, 30) << sujungti(info.eilutes) << '\n';
    }

    nuorodos << "Rasta skirtingu URL: " << urlai.size() << "\n\n";
    std::cout << "Rasta skirtingu URL: " << urlai.size() << '\n';
    for (const auto& [url, eilutes] : urlai) {
        std::string eil = lygiuoti(url, 50) + "eilutes: " + sujungti(eilutes) + '\n';
        nuorodos << eil;
        std::cout << "  " << eil;
    }
    return true;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    const std::string failas = argc > 1 ? argv[1] : "tekstas.txt";
    std::ifstream in(failas);
    if (!in) {
        std::cerr << "Nepavyko atidaryti failo: " << failas << '\n';
        return 1;
    }

    const auto tld = nuskaitytiTld("tlds.txt");
    Zodynas zodynas;
    UrlSarasas urlai;
    std::string eilute;
    for (std::size_t nr = 1; std::getline(in, eilute); ++nr) {
        std::u32string u = dekoduoti(eilute);
        if (nr == 1 && !u.empty() && u[0] == 0xFEFF) u.erase(0, 1);  // BOM
        apdorotiEilute(u, nr, tld, zodynas, urlai);
    }

    if (!isvesti(zodynas, urlai)) {
        std::cerr << "Nepavyko sukurti rezultatu failu\n";
        return 1;
    }
    std::cout << "Rezultatai: zodziai.txt, cross_reference.txt, urlai.txt\n";
}
