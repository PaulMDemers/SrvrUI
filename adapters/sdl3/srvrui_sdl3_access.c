#include "srvrui_sdl3_access.h"
#include <stdio.h>
#include <string.h>
#if defined(_WIN32) && (!defined(SRVRUI_NO_SPEECH) || !defined(SRVRUI_NO_ACCESSIBILITY))
#define COBJMACROS
#include <windows.h>
#endif
#if defined(_WIN32) && !defined(SRVRUI_NO_ACCESSIBILITY)
#include <oleacc.h>
static const GUID access_class = {0xb5f8350b,0x0548,0x48b1,{0xa6,0xee,0x88,0xbd,0x00,0xb4,0xa5,0xe7}};
static const GUID access_description = {0x4d48dfe4,0xbd3f,0x491f,{0xa6,0x48,0x49,0x2d,0x6f,0x20,0xc5,0x88}};
#endif
#if defined(_WIN32) && !defined(SRVRUI_NO_SPEECH)
#include <sapi.h>
/* Avoid a dependency on the SDK's sapi.lib. */
static const GUID voice_class = {0x96749377,0x3391,0x11d2,{0x9e,0xe3,0x00,0xc0,0x4f,0x79,0x73,0x96}};
static const GUID voice_interface = {0x6c44df74,0x72b9,0x4992,{0xa1,0xec,0xef,0x99,0x6e,0x04,0x22,0xd4}};
static int native_announce(void *context, const char *text) {
    WCHAR wide[1024];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, wide, 1024)) return 0;
    return SUCCEEDED(ISpVoice_Speak((ISpVoice *)context, wide,
        SPF_ASYNC | SPF_PURGEBEFORESPEAK | SPF_IS_NOT_XML, NULL));
}
#endif
int srvrui_sdl3_access_init(struct srvrui_sdl3_access *a, srvrui_access_announce_fn fn, void *context) {
    if (!a) return 0;
    memset(a, 0, sizeof *a);
    if (fn) { a->announce=fn; a->context=context; return 1; }
#if defined(_WIN32) && !defined(SRVRUI_NO_SPEECH)
    {
        HRESULT hr=CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        ISpVoice *voice=NULL;
        if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return 0;
        a->com_initialized=SUCCEEDED(hr);
        hr=CoCreateInstance(&voice_class, NULL, CLSCTX_ALL, &voice_interface, (void **)&voice);
        if (FAILED(hr)) { if (a->com_initialized) CoUninitialize(); memset(a,0,sizeof *a); return 0; }
        a->native_voice=voice; a->context=voice; a->announce=native_announce;
        return 1;
    }
#else
    (void)context;
    return 0;
#endif
}
#if defined(_WIN32) && !defined(SRVRUI_NO_ACCESSIBILITY)
static int msaa_announce(void *context, const char *text) {
    struct srvrui_sdl3_access *a=context;
    WCHAR wide[1024];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text, -1, wide, 1024)) { srvrui_sdl3_access_clear(a); return 0; }
    if (FAILED(IAccPropServices_SetHwndPropStr((IAccPropServices *)a->native_properties,
        (HWND)a->native_window, OBJID_CLIENT, CHILDID_SELF, access_description, wide))) { srvrui_sdl3_access_clear(a); return 0; }
    NotifyWinEvent(EVENT_OBJECT_DESCRIPTIONCHANGE, (HWND)a->native_window, OBJID_CLIENT, CHILDID_SELF);
    return 1;
}
#endif
int srvrui_sdl3_access_window(struct srvrui_sdl3_access *a, SDL_Window *window) {
    if (!a) return 0;
    memset(a,0,sizeof *a);
#if defined(_WIN32) && !defined(SRVRUI_NO_ACCESSIBILITY)
    {
        HRESULT hr;
        IAccPropServices *props=NULL;
        HWND hwnd;
        if (!window || !(hwnd=(HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL))) return 0;
        hr=CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
        if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return 0;
        a->com_initialized=SUCCEEDED(hr);
        hr=CoCreateInstance(&access_class,NULL,CLSCTX_INPROC_SERVER,&IID_IAccPropServices,(void **)&props);
        if (FAILED(hr)) { if (a->com_initialized) CoUninitialize(); memset(a,0,sizeof *a); return 0; }
        a->native_properties=props; a->native_window=hwnd; a->context=a; a->announce=msaa_announce;
        return 1;
    }
#else
    (void)window;
    return 0;
#endif
}
void srvrui_sdl3_access_clear(struct srvrui_sdl3_access *a) {
#if defined(_WIN32) && !defined(SRVRUI_NO_ACCESSIBILITY)
    if (a && a->native_properties) {
        IAccPropServices_ClearHwndProps((IAccPropServices *)a->native_properties,
            (HWND)a->native_window, OBJID_CLIENT, CHILDID_SELF, &access_description, 1);
        NotifyWinEvent(EVENT_OBJECT_DESCRIPTIONCHANGE,(HWND)a->native_window,OBJID_CLIENT,CHILDID_SELF);
    }
#else
    (void)a;
#endif
}
int srvrui_sdl3_access_available(const struct srvrui_sdl3_access *a) { return a && a->announce; }
int srvrui_sdl3_access_focus(struct srvrui_sdl3_access *a, const struct desk_semantics *s) {
    static const char *roles[]={"button","check box","radio button","switch","stepper","slider","edit","list","picker","date picker","time picker","calendar","indicator"};
    char text[1024], value[96]="";
    int n;
    const char *detail;
    if (!a || !a->announce) return 0;
    if (!s || !s->focused || (unsigned)s->role >= sizeof roles/sizeof roles[0]) { srvrui_sdl3_access_clear(a); return 0; }
    if (s->role==DESK_SEM_CHECK || s->role==DESK_SEM_RADIO || s->role==DESK_SEM_SWITCH)
        snprintf(value,sizeof value,", %s",s->value ? "checked" : "unchecked");
    else if (s->role==DESK_SEM_SLIDER || s->role==DESK_SEM_STEPPER)
        snprintf(value,sizeof value,", %ld",(long)s->value);
    detail = s->role == DESK_SEM_EDIT ? NULL : s->text;
    n=snprintf(text,sizeof text,"%s%s%s%s%s%s%s",s->name?s->name:"",s->name && *s->name?", ":"",roles[s->role],detail && *detail?", ":"",detail?detail:"",value,s->enabled?"":", disabled");
    if (n<0 || (size_t)n>=sizeof text) { srvrui_sdl3_access_clear(a); return 0; }
    return !!a->announce(a->context,text);
}
void srvrui_sdl3_access_destroy(struct srvrui_sdl3_access *a) {
    if (!a) return;
#if defined(_WIN32) && !defined(SRVRUI_NO_ACCESSIBILITY)
    if (a->native_properties) { srvrui_sdl3_access_clear(a); IAccPropServices_Release((IAccPropServices *)a->native_properties); }
#endif
#if defined(_WIN32) && !defined(SRVRUI_NO_SPEECH)
    if (a->native_voice) { ISpVoice_Speak((ISpVoice *)a->native_voice,NULL,SPF_PURGEBEFORESPEAK, NULL); ISpVoice_Release((ISpVoice *)a->native_voice); }
#endif
#if defined(_WIN32) && (!defined(SRVRUI_NO_SPEECH) || !defined(SRVRUI_NO_ACCESSIBILITY))
    if (a->com_initialized) CoUninitialize();
#endif
    memset(a,0,sizeof *a);
}
