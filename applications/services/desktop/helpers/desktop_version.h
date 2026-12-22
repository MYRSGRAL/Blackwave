#pragma once

#include <string.h>

/** На экране оставляем X.Y.Z или X.Y.Z-rc.N. Полное имя пакета доступно через device_info. */
static inline const char* desktop_version_label(const char* version) {
    if(!version) return "Dev";

    static const char prefix[] = "blackwave-";
    if(strncmp(version, prefix, sizeof(prefix) - 1) == 0) version += sizeof(prefix) - 1;
    if(*version == 'v') version++;

    static const char candidate[] = "-rc.";
    const char* part = version;
    for(unsigned i = 0; i < 4; i++) {
        const size_t digits = strspn(part, "0123456789");
        if(!digits || (digits > 1 && *part == '0')) return "Dev";
        part += digits;
        if(i < 2) {
            if(*part != '.') return "Dev";
            part++;
        } else if(!*part) {
            return version;
        } else if(i == 2 && strncmp(part, candidate, sizeof(candidate) - 1) == 0) {
            part += sizeof(candidate) - 1;
        } else {
            return "Dev";
        }
    }
    return "Dev";
}
