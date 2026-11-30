/* CalTransfer default path and ABI adapter. Shared TOML implementation: errs-lib. */
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#else
#include <errno.h>
#include <sys/stat.h>
#endif
#define CT_CONFIG_EXPORTS
#include "config_store.h"
#include "j_config.h"
#include "j_string.h"
#define CT_PATH_CAP 4096
static char g_path_error[512];
static void ct_set_error(const char *text)
{
    (void)j_str_copy(g_path_error, sizeof(g_path_error), text);
}
#ifdef _WIN32
static int
ct_utf8_to_wide(const char *text, wchar_t *out, int out_count)
{
    int required;

    if (text == NULL || out == NULL || out_count <= 0)
        return 0;

    required = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        text,
        -1,
        out,
        out_count);

    if (required == 0)
        out[0] = L'\0';

    return required != 0;
}

static int
ct_mkdir_path(const char *path)
{
    wchar_t wide_path[CT_PATH_CAP];
    DWORD error;

    if (!ct_utf8_to_wide(path, wide_path, CT_PATH_CAP))
        return 0;

    if (CreateDirectoryW(wide_path, NULL))
        return 1;

    error = GetLastError();
    return error == ERROR_ALREADY_EXISTS;
}

static int
ct_get_windows_home(char *out, int out_size)
{
    wchar_t wide_home[CT_PATH_CAP];
    DWORD count;
    int required;

    if (out == NULL || out_size <= 0)
        return 0;

    count = GetEnvironmentVariableW(
        L"USERPROFILE",
        wide_home,
        (DWORD)CT_PATH_CAP);

    if (count == 0U || count >= (DWORD)CT_PATH_CAP)
        return 0;

    required = WideCharToMultiByte(
        CP_UTF8,
        0,
        wide_home,
        -1,
        out,
        out_size,
        NULL,
        NULL);

    return required != 0;
}
#else
static int
ct_mkdir_path(const char *path)
{
    if (mkdir(path, 0700) == 0)
        return 1;

    return errno == EEXIST;
}

#endif

static int
ct_join_path(char *out,
             int out_size,
             const char *left,
             const char *separator,
             const char *right)
{
    size_t need;

    if (out == NULL || out_size <= 0 ||
        left == NULL || separator == NULL || right == NULL) {
        return 0;
    }

    need = strlen(left) + strlen(separator) + strlen(right) + 1U;
    if (need > (size_t)out_size)
        return 0;

    strcpy(out, left);
    strcat(out, separator);
    strcat(out, right);
    return 1;
}

static int
ct_build_default_path(char *out, int out_size)
{
    char config_dir[CT_PATH_CAP];
    char app_dir[CT_PATH_CAP];

#ifdef _WIN32
    char base[CT_PATH_CAP];
    if (!ct_get_windows_home(base, (int)sizeof(base))) {
        ct_set_error("USERPROFILE is unavailable; cannot resolve ~/.config.");
        return 0;
    }

    if (!ct_join_path(config_dir,
                      (int)sizeof(config_dir),
                      base,
                      "\\",
                      ".config") ||
        !ct_mkdir_path(config_dir) ||
        !ct_join_path(app_dir,
                      (int)sizeof(app_dir),
                      config_dir,
                      "\\",
                      "CalibrationTransfer") ||
        !ct_mkdir_path(app_dir) ||
        !ct_join_path(out,
                      out_size,
                      app_dir,
                      "\\",
                      "config.toml")) {
        ct_set_error("Unable to create the default configuration path.");
        return 0;
    }
#else
    const char *home;
    const char *xdg;

    xdg = getenv("XDG_CONFIG_HOME");
    if (xdg != NULL && xdg[0] != '\0') {
        if (strlen(xdg) >= sizeof(config_dir)) {
            ct_set_error("XDG_CONFIG_HOME is too long.");
            return 0;
        }
        strcpy(config_dir, xdg);
    } else {
        home = getenv("HOME");
        if (home == NULL || home[0] == '\0') {
            ct_set_error("HOME is unavailable; cannot resolve ~/.config.");
            return 0;
        }

        if (!ct_join_path(config_dir,
                          (int)sizeof(config_dir),
                          home,
                          "/",
                          ".config")) {
            ct_set_error("Configuration directory path is too long.");
            return 0;
        }
    }

    if (!ct_mkdir_path(config_dir) ||
        !ct_join_path(app_dir,
                      (int)sizeof(app_dir),
                      config_dir,
                      "/",
                      "CalibrationTransfer") ||
        !ct_mkdir_path(app_dir) ||
        !ct_join_path(out,
                      out_size,
                      app_dir,
                      "/",
                      "config.toml")) {
        ct_set_error("Unable to create the default configuration path.");
        return 0;
    }
#endif

    return 1;
}

int CT_CONFIG_CALL
ct_config_load_default(void)
{
    char path[CT_PATH_CAP];

    path[0] = '\0';
    ct_set_error("");

    if (!ct_build_default_path(path, (int)sizeof(path)))
        return -1;

    return ct_config_load_path(path);
}


int CT_CONFIG_CALL
ct_config_load_path(const char *path)
{
    g_path_error[0] = '\0';
    return j_config_load_path(path);
}

int CT_CONFIG_CALL
ct_config_save(void)
{
    g_path_error[0] = '\0';
    return j_config_save();
}

void CT_CONFIG_CALL
ct_config_close(void)
{
    g_path_error[0] = '\0';
    j_config_close();
}

int CT_CONFIG_CALL
ct_config_get_string(
    const char *section,
    const char *key,
    const char *default_value,
    char *out,
    int out_size)
{
    g_path_error[0] = '\0';
    return j_config_get_string(section, key, default_value, out, out_size);
}

int CT_CONFIG_CALL
ct_config_get_int(
    const char *section,
    const char *key,
    long default_value,
    long *out_value)
{
    g_path_error[0] = '\0';
    return j_config_get_int(section, key, default_value, out_value);
}

int CT_CONFIG_CALL
ct_config_get_bool(
    const char *section,
    const char *key,
    int default_value,
    int *out_value)
{
    g_path_error[0] = '\0';
    return j_config_get_bool(section, key, default_value, out_value);
}

int CT_CONFIG_CALL
ct_config_get_raw(
    const char *section,
    const char *key,
    char *out,
    int out_size)
{
    g_path_error[0] = '\0';
    return j_config_get_raw(section, key, out, out_size);
}

int CT_CONFIG_CALL
ct_config_set_string(
    const char *section,
    const char *key,
    const char *value)
{
    g_path_error[0] = '\0';
    return j_config_set_string(section, key, value);
}

int CT_CONFIG_CALL
ct_config_set_int(
    const char *section,
    const char *key,
    long value)
{
    g_path_error[0] = '\0';
    return j_config_set_int(section, key, value);
}

int CT_CONFIG_CALL
ct_config_set_bool(
    const char *section,
    const char *key,
    int value)
{
    g_path_error[0] = '\0';
    return j_config_set_bool(section, key, value);
}

int CT_CONFIG_CALL
ct_config_set_raw(
    const char *section,
    const char *key,
    const char *toml_value)
{
    g_path_error[0] = '\0';
    return j_config_set_raw(section, key, toml_value);
}

int CT_CONFIG_CALL
ct_config_get_path(
    char *out,
    int out_size)
{
    return j_config_get_path(out, out_size);
}

int CT_CONFIG_CALL
ct_config_get_last_error(
    char *out,
    int out_size)
{
    if (g_path_error[0] != '\0')
        return j_str_copy(out, out_size > 0 ? (size_t)out_size : 0U, g_path_error);
    return j_config_get_last_error(out, out_size);
}
