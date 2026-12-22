/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include "../src/device/p281_power.h"

int main(void)
{
	char root[] = "/tmp/p281-power-XXXXXX", flag[PATH_MAX], absent[PATH_MAX], text[32];
	FILE *f;
	DIR *d;
	struct dirent *entry;
	int files = 0;
	assert(mkdtemp(root));
	assert(snprintf(flag, sizeof flag, "%s/reboot", root) < (int)sizeof flag);
	assert(snprintf(absent, sizeof absent, "%s/absent/reboot", root) < (int)sizeof absent);
	assert(!p281_android_request(absent) && errno == ENOENT);
	assert(access(flag, F_OK) < 0);
	assert(p281_android_request(flag));
	f = fopen(flag, "r"); assert(f);
	assert(fgets(text, sizeof text, f) && !strcmp(text, "android\n"));
	assert(fgetc(f) == EOF && fclose(f) == 0);
	assert(unlink(flag) == 0 && mkdir(flag, 0700) == 0);
	assert(!p281_android_request(flag)); /* failed rename preserves existing target */
	assert((d = opendir(root)));
	while ((entry = readdir(d))) if (entry->d_name[0] != '.') {
		assert(!strcmp(entry->d_name, "reboot")); files++;
	}
	assert(closedir(d) == 0 && files == 1);
	assert(rmdir(flag) == 0 && rmdir(root) == 0);
	puts("P281 power: complete Android request, unavailable destination and failed commit preserve session state");
	return 0;
}
