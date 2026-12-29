#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace l10n {
using Str = std::string_view;

// GET_CURRENT_LANGUAGE returns a lowercase Jenkins name ID. Some builds
// return just the language, others include the region (de or de-DE).
constexpr uint32_t languageId(Str s) {
    uint32_t h=0;
    for (unsigned char c:s) { h+=c; h+=h<<10; h^=h>>6; }
    h+=h<<3; h^=h>>11;
    return h+(h<<15);
}
static_assert(languageId("de")==0x64cb58da && languageId("de-de")==0x2fcd635a);
inline Str autoTag(uint32_t id) {
    struct Tag { uint32_t id; Str code; };
    static constexpr Tag tags[]={
        {languageId("zh-hant"),"zh-tw"}, {languageId("zh-hant-tw"),"zh-tw"},
        {languageId("zh-hk"),"zh-tw"}, {languageId("zh-mo"),"zh-tw"},
        {languageId("zh-hans"),"zh"}, {languageId("zh-hans-cn"),"zh"},
        {languageId("es-419"),"es-419"},
#define LOCALE_TAG(tag) {languageId(tag),tag}
        LOCALE_TAG("en"), LOCALE_TAG("en-us"), LOCALE_TAG("en-gb"),
        LOCALE_TAG("de"), LOCALE_TAG("de-de"), LOCALE_TAG("de-at"), LOCALE_TAG("de-ch"),
        LOCALE_TAG("fr"), LOCALE_TAG("fr-fr"), LOCALE_TAG("fr-ca"),
        LOCALE_TAG("it"), LOCALE_TAG("it-it"), LOCALE_TAG("es"), LOCALE_TAG("es-es"),
        LOCALE_TAG("es-mx"), LOCALE_TAG("es-us"), LOCALE_TAG("es-ar"),
        LOCALE_TAG("pt"), LOCALE_TAG("pt-br"), LOCALE_TAG("pt-pt"),
        LOCALE_TAG("zh"), LOCALE_TAG("zh-cn"), LOCALE_TAG("zh-sg"), LOCALE_TAG("zh-tw"),
        LOCALE_TAG("ja"), LOCALE_TAG("ja-jp"), LOCALE_TAG("ko"), LOCALE_TAG("ko-kr"),
        LOCALE_TAG("ru"), LOCALE_TAG("ru-ru"), LOCALE_TAG("pl"), LOCALE_TAG("pl-pl"),
        LOCALE_TAG("hi"), LOCALE_TAG("hi-in"), LOCALE_TAG("id"), LOCALE_TAG("id-id"),
        LOCALE_TAG("ar"), LOCALE_TAG("ar-sa"), LOCALE_TAG("ar-ae"), LOCALE_TAG("ar-eg"),
        LOCALE_TAG("bn"), LOCALE_TAG("bn-bd"), LOCALE_TAG("bn-in"),
        LOCALE_TAG("ur"), LOCALE_TAG("ur-pk"), LOCALE_TAG("ur-in"),
        LOCALE_TAG("tr"), LOCALE_TAG("tr-tr"),
        LOCALE_TAG("nl"), LOCALE_TAG("nl-nl"), LOCALE_TAG("vi"), LOCALE_TAG("vi-vn"),
        LOCALE_TAG("th"), LOCALE_TAG("th-th"), LOCALE_TAG("uk"), LOCALE_TAG("uk-ua")
#undef LOCALE_TAG
    };
    for (const auto& t:tags) if (t.id==id) return t.code;
    return "en";
}

// ViceHook can load an ASI from a temporary copy. Its own DLL stays in mods.
inline HMODULE persistentModule(HMODULE self) {
    const auto loader=GetModuleHandleW(L"ViceHook.dll");
    return loader ? loader : self;
}
inline std::wstring iniPath(const wchar_t* mod) {
    std::wstring file(32768,L'\0');
    const auto n=GetModuleFileNameW(persistentModule(nullptr),file.data(),static_cast<DWORD>(file.size()));
    if (!n || n>=file.size()) return {};
    file.resize(n);
    return file.substr(0,file.find_last_of(L"\\/")+1)+mod+L".ini";
}
inline std::string normalize(std::wstring_view raw) {
    if (raw.empty()) return {}; // Auto
    if (raw.size()>32) return "en";
    std::string s;
    for (wchar_t c:raw) {
        if (c>=L'A' && c<=L'Z') c+=32;
        if (c==L'_') c=L'-';
        if (!((c>=L'a' && c<=L'z') || (c>=L'0' && c<=L'9') || c==L'-')) return "en";
        s+=static_cast<char>(c);
    }
    if (s=="auto") return {};
    if (s.front()=='-' || s.back()=='-' || s.find("--")!=Str::npos) return "en";
    const auto base=Str(s).substr(0,s.find('-'));
    if (base=="con" || base=="prn" || base=="aux" || base=="nul" ||
        (base.size()==4 && (base.starts_with("com") || base.starts_with("lpt")) &&
         base[3]>='0' && base[3]<='9')) return "en";
    return s;
}
struct Selection {
    std::string code;
    std::wstring folder;
    void read(const wchar_t* file,const wchar_t* mod) {
        if (!file || !*file) return;
        wchar_t value[36]{};
        GetPrivateProfileStringW(mod,L"Language",L"Auto",value,36,file);
        code=normalize(value);
        const std::wstring path(file);
        folder=path.substr(0,path.find_last_of(L"\\/")+1)+L"Localization\\"+mod+L"\\";
    }
    Str resolve(uint32_t native) const { return code.empty() ? autoTag(native) : Str(code); }
};

struct Entry { const char *key,*en,*de; size_t limit; };
inline Str trim(Str s) {
    while (!s.empty() && (s.front()==' ' || s.front()=='\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back()==' ' || s.back()=='\t' || s.back()=='\r')) s.remove_suffix(1);
    return s;
}
// Accept exactly the declared named fields in any order. Never evaluate
// file text as a printf pattern or allow game formatting instructions.
inline bool valid(const Entry& e,Str value) {
    if (value.empty() || value.size()>e.limit || value.find_first_of("~<>")!=Str::npos) return false;
    for (unsigned char c:value) if (c<32 || c==127) return false;
    if (!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),static_cast<int>(value.size()),nullptr,0)) return false;
    const Str base=e.en;
    if (std::count(value.begin(),value.end(),'{')!=std::count(base.begin(),base.end(),'{') ||
        std::count(value.begin(),value.end(),'}')!=std::count(base.begin(),base.end(),'}')) return false;
    for (size_t i=base.find('{'); i!=Str::npos; i=base.find('{',i+1)) {
        const auto token=base.substr(i,base.find('}',i)-i+1);
        if (value.find(token)==Str::npos) return false;
    }
    return true;
}
using Args=std::initializer_list<std::pair<Str,Str>>;
inline std::string expand(Str pattern,Args args) {
    std::string out;
    while (!pattern.empty()) {
        const auto i=pattern.find('{');
        out+=pattern.substr(0,i);
        if (i==Str::npos) break;
        const auto end=pattern.find('}',i);
        if (end==Str::npos) break;
        const auto key=pattern.substr(i+1,end-i-1);
        for (auto [k,v]:args) if (key==k) { out+=v; break; }
        pattern.remove_prefix(end+1);
    }
    return out;
}

template<auto& entries> struct Text {
    const std::string* strings{};
    bool german{},comma{},spaceGroups{};
    // Built-in, file-independent views for archive migration and offline hosts.
    constexpr Text(bool de=false):german(de),comma(de) {}
    const char* operator()(size_t key) const {
        if (strings && !strings[key].empty()) return strings[key].c_str();
        return german ? entries[key].de : entries[key].en;
    }
    std::string format(size_t key,Args args) const { return expand((*this)(key),args); }
    char decimal() const { return comma ? ',' : '.'; }
    char thousands() const { return spaceGroups ? ' ' : comma ? '.' : ','; }
};

template<auto& entries> struct Pack {
    std::array<std::string,std::size(entries)> strings{};
    std::string code;
    std::wstring folder;
    Text<entries> view;
    size_t accepted{};
    void overlay(Str tag) {
        if (folder.empty()) return;
        const auto path=folder+std::wstring(tag.begin(),tag.end())+L".ini";
        std::string data(65537,'\0');
        HANDLE inputFile=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                             nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (inputFile==INVALID_HANDLE_VALUE) return;
        DWORD got{};
        const auto ok=ReadFile(inputFile,data.data(),static_cast<DWORD>(data.size()),&got,nullptr);
        CloseHandle(inputFile);
        if (!ok || got==0 || got>=data.size()) return;
        Str rest(data.data(),got);
        if (rest.starts_with("\xef\xbb\xbf")) rest.remove_prefix(3);
        bool inText=false;
        while (!rest.empty()) {
            const auto nl=rest.find('\n');
            const auto line=trim(rest.substr(0,nl));
            rest.remove_prefix(nl==Str::npos ? rest.size() : nl+1);
            if (line.empty() || line[0]==';' || line[0]=='#') continue;
            if (line[0]=='[') { inText=line=="[Text]"; continue; }
            const auto eq=line.find('=');
            if (!inText || eq==Str::npos) continue;
            const auto key=trim(line.substr(0,eq)), value=trim(line.substr(eq+1));
            for (size_t i=0;i<strings.size();++i) if (entries[i].key==key) {
                if (valid(entries[i],value)) { strings[i]=value; ++accepted; }
                break;
            }
        }
    }
    Text<entries> select(const Selection& cfg,uint32_t native) {
        const auto tag=cfg.resolve(native);
        if (tag==code && cfg.folder==folder) return view;
        folder=cfg.folder;
        code=tag;
        accepted=0;
        for (auto& s:strings) s.clear();
        const auto base=tag.substr(0,tag.find('-'));
        view=Text<entries>(base=="de");
        view.comma=view.german || base=="fr" || base=="es" || base=="pt" || base=="it" ||
            base=="id" || base=="ru" || base=="pl" || base=="tr";
        view.spaceGroups=base=="fr" || base=="ru" || base=="pl";
        view.strings=strings.data();
        overlay(base);
        if (tag!=base) {
            if (tag=="zh-hant" || tag=="zh-hk" || tag=="zh-mo" || tag=="zh-hant-tw") overlay("zh-tw");
            overlay(tag);
        }
        return view;
    }
};
} // namespace l10n
