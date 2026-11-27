// Native mod library skeleton for an IL2CPP Unity game (private server use).
// Build as a shared library (.so) with the Android NDK or a Linux toolchain,
// and link against Dobby (https://github.com/jmpews/Dobby) for inline hooks.
//
// All "TODO" names must be replaced with the game's real namespace/class/method
// names, found by dumping metadata with Il2CppDumper.

#include <dlfcn.h>
#include <unistd.h>
#include <pthread.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <atomic>
#include "dobby.h"

// ---- minimal il2cpp API (exported by libil2cpp.so) ----
struct Il2CppDomain; struct Il2CppAssembly; struct Il2CppImage;
struct Il2CppClass;  struct Il2CppThread;
struct MethodInfo { void* methodPointer; /* rest unused here */ };

static Il2CppDomain*   (*il2cpp_domain_get)();
static Il2CppThread*   (*il2cpp_thread_attach)(Il2CppDomain*);
static const Il2CppAssembly** (*il2cpp_domain_get_assemblies)(const Il2CppDomain*, size_t*);
static const Il2CppImage* (*il2cpp_assembly_get_image)(const Il2CppAssembly*);
static const char*     (*il2cpp_image_get_name)(const Il2CppImage*);
static Il2CppClass*    (*il2cpp_class_from_name)(const Il2CppImage*, const char*, const char*);
static const MethodInfo* (*il2cpp_class_get_method_from_name)(Il2CppClass*, const char*, int);

// Toggles shared with the menu (menu.cpp)
std::atomic<bool>  g_god{false};
std::atomic<bool>  g_fly{false};
std::atomic<bool>  g_aim{false};
std::atomic<float> g_flySpeed{12.0f};
std::atomic<float> g_aimSmooth{0.35f};
void menu_init();   // defined in menu.cpp

// ---- hooks ----
// TODO: match the real signature. For instance methods, the first arg is `this`.
static void (*orig_TakeDamage)(void* self, float amount, const MethodInfo*);
static void hook_TakeDamage(void* self, float amount, const MethodInfo* mi) {
    if (g_god) return;                  // swallow damage
    orig_TakeDamage(self, amount, mi);
}

static void (*orig_PlayerUpdate)(void* self, const MethodInfo*);
static void hook_PlayerUpdate(void* self, const MethodInfo* mi) {
    orig_PlayerUpdate(self, mi);
    if (g_fly) {
        // TODO: write to the player's position/velocity fields via offsets from
        // the dump (e.g. *(float*)((char*)self + 0x1A4) = ...), or call
        // Transform.set_position / CharacterController.Move through il2cpp.
    }
    if (g_aim) {
        // TODO: find the nearest target (keep a list from a hooked Enemy.Update),
        // compute yaw/pitch to it, and write the player's look fields.
    }
}

static const MethodInfo* find_method(const char* asmName, const char* ns,
                                     const char* cls, const char* method, int argc) {
    size_t n = 0;
    auto asms = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &n);
    for (size_t i = 0; i < n; i++) {
        auto img = il2cpp_assembly_get_image(asms[i]);
        if (strcmp(il2cpp_image_get_name(img), asmName) != 0) continue;
        auto k = il2cpp_class_from_name(img, ns, cls);
        return k ? il2cpp_class_get_method_from_name(k, method, argc) : nullptr;
    }
    return nullptr;
}

static void* worker(void*) {
    void* lib = nullptr;
    while (!(lib = dlopen("libil2cpp.so", RTLD_NOLOAD | RTLD_NOW))) sleep(1);

    #define RESOLVE(name) *(void**)&name = dlsym(lib, #name)
    RESOLVE(il2cpp_domain_get); RESOLVE(il2cpp_thread_attach);
    RESOLVE(il2cpp_domain_get_assemblies); RESOLVE(il2cpp_assembly_get_image);
    RESOLVE(il2cpp_image_get_name); RESOLVE(il2cpp_class_from_name);
    RESOLVE(il2cpp_class_get_method_from_name);

    menu_init();   // overlay hooks (EGL + input)
    sleep(5);   // let the game finish initializing
    il2cpp_thread_attach(il2cpp_domain_get());

    // TODO: real names from the dump
    if (auto m = find_method("Assembly-CSharp.dll", "", "Player", "TakeDamage", 1))
        DobbyHook(m->methodPointer, (void*)hook_TakeDamage, (void**)&orig_TakeDamage);
    if (auto m = find_method("Assembly-CSharp.dll", "", "Player", "Update", 0))
        DobbyHook(m->methodPointer, (void*)hook_PlayerUpdate, (void**)&orig_PlayerUpdate);
    return nullptr;
}

__attribute__((constructor)) static void on_load() {
    pthread_t t;
    pthread_create(&t, nullptr, worker, nullptr);
    pthread_detach(t);
}
