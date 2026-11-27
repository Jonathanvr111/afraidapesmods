// ImGui mod menu overlay (Android, OpenGL ES 3). Touch friendly.
// Needs the Dear ImGui sources in your build:
//   imgui.cpp, imgui_draw.cpp, imgui_tables.cpp, imgui_widgets.cpp,
//   backends/imgui_impl_opengl3.cpp, backends/imgui_impl_android.cpp
// Link: -lEGL -lGLESv3 -landroid -ldobby

#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/input.h>
#include <dlfcn.h>
#include <atomic>
#include "dobby.h"
#include "imgui.h"
#include "backends/imgui_impl_android.h"
#include "backends/imgui_impl_opengl3.h"

extern std::atomic<bool>  g_fly, g_aim;
extern std::atomic<float> g_flySpeed, g_aimSmooth;

static bool g_inited = false;
static bool g_open   = true;

// ---------- styling ----------
static void apply_theme() {
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowRounding = 10; st.FrameRounding = 6; st.GrabRounding = 6;
    st.TabRounding = 6;     st.WindowBorderSize = 0; st.FrameBorderSize = 0;
    st.WindowPadding = ImVec2(14, 12);

    ImVec4 bg      = ImVec4(0.07f, 0.07f, 0.09f, 0.96f);
    ImVec4 panel   = ImVec4(0.12f, 0.12f, 0.15f, 1.00f);
    ImVec4 accent  = ImVec4(0.90f, 0.20f, 0.30f, 1.00f);   // change to taste
    ImVec4 accentH = ImVec4(1.00f, 0.35f, 0.42f, 1.00f);

    ImVec4* c = st.Colors;
    c[ImGuiCol_WindowBg]       = bg;
    c[ImGuiCol_TitleBg]        = panel;
    c[ImGuiCol_TitleBgActive]  = panel;
    c[ImGuiCol_FrameBg]        = panel;
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.18f, 0.22f, 1);
    c[ImGuiCol_FrameBgActive]  = ImVec4(0.22f, 0.22f, 0.27f, 1);
    c[ImGuiCol_CheckMark]      = accent;
    c[ImGuiCol_SliderGrab]     = accent;
    c[ImGuiCol_SliderGrabActive] = accentH;
    c[ImGuiCol_Button]         = accent;
    c[ImGuiCol_ButtonHovered]  = accentH;
    c[ImGuiCol_ButtonActive]   = accentH;
    c[ImGuiCol_Tab]            = panel;
    c[ImGuiCol_TabHovered]     = accentH;
    c[ImGuiCol_TabActive]      = accent;
    c[ImGuiCol_Separator]      = ImVec4(0.25f, 0.25f, 0.30f, 1);
}

// ---------- drawing ----------
static void draw_menu() {
    ImGuiIO& io = ImGui::GetIO();

    // Floating open/close button (top-left)
    ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_Always);
    ImGui::Begin("##toggle", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove);
    if (ImGui::Button(g_open ? "Hide" : "Menu")) g_open = !g_open;
    ImGui::End();

    if (!g_open) return;

    // Draggable by its title bar
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.05f, io.DisplaySize.y * 0.15f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x * 0.42f, io.DisplaySize.y * 0.55f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Afraid Apes  |  Panel", nullptr, ImGuiWindowFlags_NoCollapse);

    if (ImGui::BeginTabBar("tabs")) {
        if (ImGui::BeginTabItem("Player")) {
            bool fly = g_fly; float speed = g_flySpeed;
            if (ImGui::Checkbox("Fly", &fly)) g_fly = fly;
            ImGui::BeginDisabled(!fly);
            if (ImGui::SliderFloat("Speed", &speed, 1.f, 50.f, "%.0f")) g_flySpeed = speed;
            ImGui::EndDisabled();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Combat")) {
            bool aim = g_aim; float smooth = g_aimSmooth;
            if (ImGui::Checkbox("Aimbot", &aim)) g_aim = aim;
            ImGui::BeginDisabled(!aim);
            if (ImGui::SliderFloat("Smoothing", &smooth, 0.05f, 1.f, "%.2f")) g_aimSmooth = smooth;
            ImGui::EndDisabled();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::Separator();
    ImGui::TextDisabled("Private server use only");
    ImGui::End();
}

// ---------- eglSwapBuffers hook ----------
static EGLBoolean (*orig_eglSwapBuffers)(EGLDisplay, EGLSurface);
static EGLBoolean hook_eglSwapBuffers(EGLDisplay dpy, EGLSurface surf) {
    EGLint w = 0, h = 0;
    eglQuerySurface(dpy, surf, EGL_WIDTH, &w);
    eglQuerySurface(dpy, surf, EGL_HEIGHT, &h);
    if (w <= 0 || h <= 0) return orig_eglSwapBuffers(dpy, surf);

    if (!g_inited) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
        io.FontGlobalScale = (h / 1080.0f) * 2.5f;       // readable on phones
        ImGui::StyleColorsDark();
        apply_theme();
        ImGui::GetStyle().ScaleAllSizes(h / 1080.0f * 2.0f);
        ImGui_ImplAndroid_Init(nullptr);
        ImGui_ImplOpenGL3_Init("#version 300 es");
        g_inited = true;
    }

    ImGui::GetIO().DisplaySize = ImVec2((float)w, (float)h);
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplAndroid_NewFrame();
    ImGui::NewFrame();
    draw_menu();
    ImGui::Render();

    // Save/restore GL state the game may rely on
    GLint prog; glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    glViewport(0, 0, w, h);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glUseProgram(prog);

    return orig_eglSwapBuffers(dpy, surf);
}

// ---------- touch input hook ----------
// Every input event the game reads is also passed to ImGui.
static int32_t (*orig_getEvent)(AInputQueue*, AInputEvent**);
static int32_t hook_getEvent(AInputQueue* q, AInputEvent** ev) {
    int32_t r = orig_getEvent(q, ev);
    if (r >= 0 && ev && *ev && g_inited)
        ImGui_ImplAndroid_HandleInputEvent(*ev);
    return r;
}

void menu_init() {
    void* egl = dlopen("libEGL.so", RTLD_NOW);
    void* swap = egl ? dlsym(egl, "eglSwapBuffers") : nullptr;
    if (swap) DobbyHook(swap, (void*)hook_eglSwapBuffers, (void**)&orig_eglSwapBuffers);

    void* andr = dlopen("libandroid.so", RTLD_NOW);
    void* ge = andr ? dlsym(andr, "AInputQueue_getEvent") : nullptr;
    if (ge) DobbyHook(ge, (void*)hook_getEvent, (void**)&orig_getEvent);
}
