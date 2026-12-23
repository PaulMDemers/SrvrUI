#include "srvrui_sdl3_access.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <SDL3/SDL.h>
#if defined(_WIN32) && !defined(SRVRUI_NO_ACCESSIBILITY)
#define COBJMACROS
#include <windows.h>
#include <oleacc.h>
#endif
static int capture(void *ctx,const char *text) { strcpy((char *)ctx,text); return 1; }
#if defined(_WIN32) && !defined(SRVRUI_NO_ACCESSIBILITY)
static void check_description(HWND hwnd, const wchar_t *expected) {
    IAccessible *accessible=NULL;
    VARIANT child;
    BSTR description=NULL;
    HRESULT hr=AccessibleObjectFromWindow(hwnd,OBJID_CLIENT,&IID_IAccessible,(void **)&accessible);
    assert(SUCCEEDED(hr) && accessible);
    VariantInit(&child); child.vt=VT_I4; child.lVal=CHILDID_SELF;
    hr=IAccessible_get_accDescription(accessible,child,&description);
    if (expected) { assert(SUCCEEDED(hr) && description && wcscmp(description,expected)==0); }
    else { assert(hr == S_FALSE || (SUCCEEDED(hr) && (!description || !*description))); }
    SysFreeString(description);
    IAccessible_Release(accessible);
}
static void test_native_window(void) {
    SDL_Window *window;
    struct srvrui_sdl3_access a;
    struct desk_semantics s;
    HWND hwnd;
    if (!SDL_Init(SDL_INIT_VIDEO)) { printf("MSAA test skipped: SDL video unavailable\n"); return; }
    if (strcmp(SDL_GetCurrentVideoDriver(),"windows") != 0) { printf("MSAA test skipped: non-Windows video driver\n"); SDL_Quit(); return; }
    window=SDL_CreateWindow("MSAA test",100,100,SDL_WINDOW_HIDDEN); assert(window);
    hwnd=(HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(window),SDL_PROP_WINDOW_WIN32_HWND_POINTER,NULL); assert(hwnd);
    assert(srvrui_sdl3_access_window(&a,window));
    memset(&s,0,sizeof s); s.role=DESK_SEM_CHECK; s.name="Sound"; s.value=1; s.enabled=1; s.focused=1;
    assert(srvrui_sdl3_access_focus(&a,&s));
    check_description(hwnd,L"Sound, check box, checked");
    printf("MSAA description readback: verified\n");
    s.role=DESK_SEM_EDIT; s.name="Password"; s.text="secret";
    assert(srvrui_sdl3_access_focus(&a,&s)); check_description(hwnd,L"Password, edit");
    srvrui_sdl3_access_clear(&a); check_description(hwnd,NULL);
    assert(srvrui_sdl3_access_focus(&a,&s));
    s.focused=0; assert(!srvrui_sdl3_access_focus(&a,&s)); check_description(hwnd,NULL);
    s.focused=1; assert(srvrui_sdl3_access_focus(&a,&s));
    srvrui_sdl3_access_destroy(&a); check_description(hwnd,NULL);
    SDL_DestroyWindow(window); SDL_Quit();
}
#endif
int main(void) {
    struct srvrui_sdl3_access a;
    struct desk_semantics s;
    char result[1024]="";
    memset(&s,0,sizeof s);
    s.role=DESK_SEM_CHECK; s.name="Sound"; s.enabled=1; s.focused=1; s.value=1;
    assert(srvrui_sdl3_access_init(&a,capture,result));
    assert(srvrui_sdl3_access_available(&a));
    assert(srvrui_sdl3_access_focus(&a,&s));
    assert(strcmp(result,"Sound, check box, checked")==0);
    s.role=DESK_SEM_EDIT; s.name="Password"; s.text="secret";
    assert(srvrui_sdl3_access_focus(&a,&s));
    assert(strcmp(result,"Password, edit")==0);
    s.focused=0; assert(!srvrui_sdl3_access_focus(&a,&s));
    srvrui_sdl3_access_destroy(&a);
    assert(!srvrui_sdl3_access_available(&a));
    assert(!srvrui_sdl3_access_focus(&a,&s));
    { int available=srvrui_sdl3_access_init(&a,NULL,NULL);
      printf("Native speech provider: %s\n", available ? "available" : "unavailable");
      assert(!!available == !!srvrui_sdl3_access_available(&a));
#if !defined(_WIN32) || defined(SRVRUI_NO_SPEECH)
      assert(!available);
#endif
      srvrui_sdl3_access_destroy(&a);
      assert(!srvrui_sdl3_access_available(&a));
      assert(!srvrui_sdl3_access_focus(&a,&s)); }
#if defined(_WIN32) && !defined(SRVRUI_NO_ACCESSIBILITY)
    test_native_window();
#endif
    return 0;
}
