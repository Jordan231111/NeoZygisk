#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <lsplt.hpp>

void spoof_virtual_maps(const char *, bool);

static void *named_map(const char *directory, const char *name, int protection, size_t size) {
    const std::string path = std::string(directory) + "/" + std::to_string(getpid()) + "-" + name;
    const int fd = open(path.c_str(), O_CREAT | O_EXCL | O_RDWR | O_CLOEXEC, 0600);
    if (fd < 0 || ftruncate(fd, size)) {
        perror("test file");
        exit(2);
    }
    void *result = mmap(nullptr, size, protection, MAP_PRIVATE, fd, 0);
    close(fd);
    unlink(path.c_str());
    if (result == MAP_FAILED) {
        perror("mmap");
        exit(2);
    }
    memcpy(result, "compat-marker", 14);
    return result;
}

static int protection(void *address) {
    for (const auto &map : lsplt::MapInfo::Scan()) {
        if (map.start <= reinterpret_cast<uintptr_t>(address) &&
            reinterpret_cast<uintptr_t>(address) < map.end) {
            return map.perms;
        }
    }
    return -1;
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    const size_t size = static_cast<size_t>(sysconf(_SC_PAGESIZE));
    const int rw = PROT_READ | PROT_WRITE;
    const int rwx = rw | PROT_EXEC;
    void *unrelated = named_map(argv[1], "unrelated", rwx, size);
    void *first_target = named_map(argv[1], "selected-first", rwx, size);
    void *read_write = named_map(argv[1], "selected-rw", rw, size);
    void *anonymous = mmap(nullptr, size, rwx, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (anonymous == MAP_FAILED) return 2;

    spoof_virtual_maps("-selected-", false);
    if (protection(first_target) != rwx || protection(unrelated) != rwx) return 3;

    void *target = named_map(argv[1], "selected-second", rwx, size);
    spoof_virtual_maps("-selected-", true);
    if (protection(unrelated) != rwx || protection(anonymous) != rwx) {
        fputs("FAIL: unrelated mutable mappings lost write permission\n", stderr);
        return 10;
    }
    if (protection(target) != (PROT_READ | PROT_EXEC) || protection(read_write) != rw) return 11;
    if (memcmp(target, "compat-marker", 14) || memcmp(read_write, "compat-marker", 14)) return 12;

    // Exercise the same kind of mutable-state write that failed in Frida's Zymbiote page.
    *reinterpret_cast<volatile uintptr_t *>(static_cast<char *>(unrelated) + 0x18) = 0;
    for (void *address : {unrelated, first_target, read_write, target, anonymous}) munmap(address, size);
    puts("PASS: selected mappings cleaned; unrelated mutable mappings preserved");
    return 0;
}
