#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "config_store.h"

int main(void)
{
    const char *path = "build/tests/caltransfer-config-test.toml";
    char text[128];
    long number;
    int flag;
    (void)remove(path);
    assert(ct_config_load_path(path) == 0);
    assert(ct_config_set_string("ui", "name", "CalTransfer") == 0);
    assert(ct_config_set_int("ui", "number", 42L) == 0);
    assert(ct_config_set_bool("ui", "flag", 1) == 0);
    assert(ct_config_save() == 0);
    ct_config_close();
    assert(ct_config_load_path(path) == 0);
    assert(ct_config_get_string("ui", "name", "", text, sizeof(text)) == 1);
    assert(strcmp(text, "CalTransfer") == 0);
    assert(ct_config_get_int("ui", "number", 0L, &number) == 1 && number == 42L);
    assert(ct_config_get_bool("ui", "flag", 0, &flag) == 1 && flag == 1);
    ct_config_close();
    assert(remove(path) == 0);
    puts("CalTransfer config adapter tests passed");
    return 0;
}
