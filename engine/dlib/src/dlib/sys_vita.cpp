// Copyright 2020-2026 The Defold Foundation
// Copyright 2014-2020 King
// Copyright 2009-2014 Ragnar Svensson, Christian Murray
// Licensed under the Defold License version 1.0 (the "License"); you may not use
// this file except in compliance with the License.
//
// You may obtain a copy of the License at
// https://www.defold.com/license
//
// Unless required by applicable law or agreed to in writing, software distributed
// under the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
// CONDITIONS OF ANY KIND, either express or implied. See the License for the
// specific language governing permissions and limitations under the License.

// PlayStation Vita system services.
//
// v1 is a homebrew target: the VPK is mounted read-only at app0:/ and writable
// data lives under ux0:data/. Networking and URL opening are deliberately not
// implemented.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "sys.h"
#include "sys_private.h"
#include "dstrings.h"
#include "log.h"
#include "path.h"

namespace dmSys
{
    static const char* const VITA_APP_ROOT = "ux0:data";

    static Result EnsureDirectory(const char* path, uint32_t mode)
    {
        if (mkdir(path, (mode_t)mode) == 0)
            return RESULT_OK;
        if (errno == EEXIST)
            return RESULT_OK;
        return ErrnoToResult(errno);
    }

    FILE* FileOpen64(const char* path)
    {
        return fopen(path, "rb");
    }

    int FileSeek64(FILE* file, uint64_t offset)
    {
        return fseeko(file, (off_t)offset, SEEK_SET);
    }

    char* GetEnv(const char* name)
    {
        return getenv(name);
    }

    Result GetCwd(char* path, uint32_t path_len)
    {
        if (!getcwd(path, path_len))
            return ErrnoToResult(errno);
        return RESULT_OK;
    }

    Result ChDir(const char* path)
    {
        if (chdir(path) != 0)
            return ErrnoToResult(errno);
        return RESULT_OK;
    }

    Result GetAbsolutePath(const char* path, char* path_out, uint32_t path_len)
    {
        // Device paths (app0:/, ux0:/) and absolute paths are already absolute.
        if (path[0] == '/' || strchr(path, ':') != 0)
        {
            if (dmStrlCpy(path_out, path, path_len) >= path_len)
                return RESULT_INVAL;
            return RESULT_OK;
        }

        char cwd[DMPATH_MAX_PATH];
        Result result = GetCwd(cwd, sizeof(cwd));
        if (result != RESULT_OK)
            return result;

        if (dmSnPrintf(path_out, path_len, "%s/%s", cwd, path) >= (int)path_len)
            return RESULT_INVAL;
        dmPath::Normalize(path_out, path_out, path_len);
        return RESULT_OK;
    }

    Result GetHostFileName(char* buffer, size_t buffer_size, const char* path)
    {
        return GetHostFileNameImpl(buffer, buffer_size, path, DM_HOSTFS);
    }

    void SetNetworkConnectivityHost(const char* host)
    {
        (void)host;
    }

    NetworkConnectivity GetNetworkConnectivity()
    {
        return NETWORK_DISCONNECTED;
    }

    Result Rename(const char* dst_filename, const char* src_filename)
    {
        return rename(src_filename, dst_filename) == 0 ? RESULT_OK : ErrnoToResult(errno);
    }

    Result GetApplicationSavePath(const char* application_name, char* path, uint32_t path_len)
    {
        return GetApplicationSupportPath(application_name, path, path_len);
    }

    Result GetApplicationSupportPath(const char* application_name, char* path_out, uint32_t path_len)
    {
        EnsureDirectory(VITA_APP_ROOT, 0777);
        if (dmSnPrintf(path_out, path_len, "%s/%s", VITA_APP_ROOT, application_name) >= (int)path_len)
            return RESULT_INVAL;
        return EnsureDirectory(path_out, 0777);
    }

    Result OpenURL(const char* url, const char* target)
    {
        (void)url;
        (void)target;
        return RESULT_UNKNOWN;
    }

    Result GetApplicationPath(char* path_out, uint32_t path_len)
    {
        return dmStrlCpy(path_out, "app0:", path_len) >= path_len ? RESULT_INVAL : RESULT_OK;
    }

    Result GetResourcesPath(int argc, char* argv[], char* path, uint32_t path_len)
    {
        (void)argc;
        (void)argv;
        return dmStrlCpy(path, "app0:/", path_len) >= path_len ? RESULT_INVAL : RESULT_OK;
    }

    Result GetLogPath(char* path, uint32_t path_len)
    {
        char support[DMPATH_MAX_PATH];
        Result result = GetApplicationSupportPath(DMSYS_APPLICATION_NAME, support, sizeof(support));
        if (result != RESULT_OK)
            return result;
        if (dmSnPrintf(path, path_len, "%s/logs", support) >= (int)path_len)
            return RESULT_INVAL;
        return EnsureDirectory(path, 0777);
    }

    void FillTimeZone(SystemInfo* info)
    {
        info->m_GmtOffset = 0;
    }

    void GetSystemInfo(SystemInfo* info)
    {
        memset(info, 0, sizeof(*info));
        dmStrlCpy(info->m_SystemName, "PlayStation Vita", sizeof(info->m_SystemName));
        dmStrlCpy(info->m_SystemVersion, "VitaSDK", sizeof(info->m_SystemVersion));
        dmStrlCpy(info->m_Manufacturer, "Sony", sizeof(info->m_Manufacturer));
        dmStrlCpy(info->m_DeviceModel, "PS Vita", sizeof(info->m_DeviceModel));
        const char* lang = getenv("LANG");
        FillLanguageTerritory(lang ? lang : "en_US", info);
        FillTimeZone(info);
    }

    void GetSecureInfo(SystemInfo* info)
    {
        (void)info;
    }

    bool GetApplicationInfo(const char* id, ApplicationInfo* info)
    {
        (void)id;
        memset(info, 0, sizeof(*info));
        return false;
    }

    bool ResourceExists(const char* path)
    {
        struct stat file_stat;
        return stat(path, &file_stat) == 0;
    }

    Result ResourceSize(const char* path, uint32_t* resource_size)
    {
        struct stat file_stat;
        if (stat(path, &file_stat) != 0)
            return RESULT_NOENT;
        if (!S_ISREG(file_stat.st_mode))
            return RESULT_NOENT;
        *resource_size = (uint32_t)file_stat.st_size;
        return RESULT_OK;
    }

    Result LoadResource(const char* path, void* buffer, uint32_t buffer_size, uint32_t* resource_size)
    {
        *resource_size = 0;
        struct stat file_stat;
        if (stat(path, &file_stat) != 0)
            return ErrnoToResult(errno);
        if (!S_ISREG(file_stat.st_mode))
            return RESULT_NOENT;
        if ((uint32_t)file_stat.st_size > buffer_size)
            return RESULT_INVAL;

        FILE* file = fopen(path, "rb");
        if (!file)
            return ErrnoToResult(errno);
        size_t nread = fread(buffer, 1, (size_t)file_stat.st_size, file);
        fclose(file);
        if (nread != (size_t)file_stat.st_size)
            return RESULT_IO;
        *resource_size = (uint32_t)file_stat.st_size;
        return RESULT_OK;
    }

    Result LoadResourcePartial(const char* path, uint32_t offset, uint32_t size, void* buffer, uint32_t* nread)
    {
        if (buffer == 0 || size == 0)
            return RESULT_INVAL;
        *nread = 0;

        struct stat file_stat;
        if (stat(path, &file_stat) != 0)
            return ErrnoToResult(errno);
        if (!S_ISREG(file_stat.st_mode))
            return RESULT_NOENT;

        FILE* file = fopen(path, "rb");
        if (!file)
            return RESULT_NOENT;
        if (fseeko(file, (off_t)offset, SEEK_SET) != 0)
        {
            fclose(file);
            return ErrnoToResult(errno);
        }
        size_t read = fread(buffer, 1, size, file);
        if (ferror(file))
        {
            fclose(file);
            return ErrnoToResult(errno);
        }
        fclose(file);
        *nread = (uint32_t)read;
        return RESULT_OK;
    }

    Result Rmdir(const char* path)
    {
        return rmdir(path) == 0 ? RESULT_OK : ErrnoToResult(errno);
    }

    Result Mkdir(const char* path, uint32_t mode)
    {
        if (mkdir(path, (mode_t)mode) == 0)
            return RESULT_OK;
        return ErrnoToResult(errno);
    }

    Result IsDir(const char* path)
    {
        struct stat path_stat;
        if (stat(path, &path_stat) != 0)
            return ErrnoToResult(errno);
        return S_ISDIR(path_stat.st_mode) ? RESULT_OK : RESULT_UNKNOWN;
    }

    bool Exists(const char* path)
    {
        struct stat path_stat;
        return stat(path, &path_stat) == 0;
    }

    Result IterateTree(const char* dirpath, bool recursive, bool call_before, void* ctx, void (*callback)(void* ctx, const char* path, bool isdir))
    {
        DIR* dir = opendir(dirpath);
        if (!dir)
            return RESULT_NOENT;

        if (call_before)
            callback(ctx, dirpath, true);

        Result result = RESULT_OK;
        struct dirent* entry = 0;
        while ((entry = readdir(dir)))
        {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;

            char abs_path[DMPATH_MAX_PATH];
            dmSnPrintf(abs_path, sizeof(abs_path), "%s/%s", dirpath, entry->d_name);

            struct stat path_stat;
            if (stat(abs_path, &path_stat) != 0)
            {
                if (errno == ENOENT)
                    continue;
                result = ErrnoToResult(errno);
                break;
            }

            bool isdir = S_ISDIR(path_stat.st_mode);
            if (call_before)
                callback(ctx, abs_path, isdir);

            if (isdir && recursive && Exists(abs_path))
            {
                result = IterateTree(abs_path, recursive, call_before, ctx, callback);
                if (result != RESULT_OK)
                    break;
            }

            if (!call_before)
                callback(ctx, abs_path, isdir);
        }

        if (result == RESULT_OK && !call_before)
            callback(ctx, dirpath, true);

        closedir(dir);
        return result;
    }

    Result Unlink(const char* path)
    {
        return unlink(path) == 0 ? RESULT_OK : ErrnoToResult(errno);
    }

    Result Stat(const char* path, StatInfo* stat_info)
    {
        struct stat info;
        if (stat(path, &info) != 0)
            return RESULT_NOENT;
        stat_info->m_Size = (uint64_t)info.st_size;
        stat_info->m_Mode = info.st_mode;
        stat_info->m_AccessTime = (uint32_t)info.st_atime;
        stat_info->m_ModifiedTime = (uint32_t)info.st_mtime;
        return RESULT_OK;
    }

    int StatIsDir(const StatInfo* stat_info)
    {
        return S_ISDIR(stat_info->m_Mode);
    }

    int StatIsFile(const StatInfo* stat_info)
    {
        return S_ISREG(stat_info->m_Mode);
    }
} // namespace dmSys
