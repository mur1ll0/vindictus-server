// classes <patched client.dll> <folders with its dependencies, separated by ;>: loads the DLL for real (its global constructors run) and
// checks the list of network classes the engine will compare with the one of the server.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>

struct Table { unsigned char* props; int count; void* decoder; const char* name; };
struct Class { void* create; void* create_event; const char* name; Table* table; Class* next; int id; };

static LONG WINAPI report(EXCEPTION_POINTERS* e) {
    std::printf("exception %08lx at %p\n", e->ExceptionRecord->ExceptionCode, e->ExceptionRecord->ExceptionAddress);
    std::fflush(stdout);
    return EXCEPTION_EXECUTE_HANDLER;
}

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    SetUnhandledExceptionFilter(report);
    SetEnvironmentVariableA("PATH", argv[2]);
    auto* dll = reinterpret_cast<unsigned char*>(LoadLibraryA(argv[1]));
    if (!dll) return std::printf("load failed: %lu\n", GetLastError()), 3;
    int classes = 0, wrong = 0;
    Class* found = nullptr;
    for (Class* c = *reinterpret_cast<Class**>(dll + 0xcd3710); c; c = c->next) {
        ++classes;
        wrong += !c->create && !c->create_event;
        if (!std::strcmp(c->name, "CHookAnchorProp")) found = c;
    }
    wrong += !found || std::strcmp(found->table->name, "DT_CHookAnchorProp") || found->table->count != 1 ||
             std::strcmp(*reinterpret_cast<char**>(found->table->props), "baseclass") ||
             std::strcmp((*reinterpret_cast<Table**>(found->table->props + 0x28))->name, "DT_BaseAnimating");
    std::printf("%d network classes, %d wrong\n", classes, wrong);
    return wrong != 0;
}
