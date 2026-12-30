#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// repo github packages
#define REPO_URL                                                               \
  "https://raw.githubusercontent.com/miyazaki-999/spectre-packages/main"

// struktur isi recipe
typedef struct {
  char url[512];
  char bin[128];
} Recipe;

// re the recipe
int parse_recipe(const char *filepath, Recipe *rec) {
  FILE *file = fopen(filepath, "r");
  if (!file)
    return 0;

  char line[640];
  rec->url[0] = '\0';
  rec->bin[0] = '\0';

  while (fgets(line, sizeof(line), file)) {
    line[strcspn(line, "\r\n")] = 0;

    if (strncmp(line, "URL=", 4) == 0) {
      strncpy(rec->url, line + 4, sizeof(rec->url) - 1);
    } else if (strncmp(line, "BIN=", 4) == 0) {
      strncpy(rec->bin, line + 4, sizeof(rec->bin) - 1);
    }
  }
  fclose(file);
  return (strlen(rec->url) > 0 && strlen(rec->bin) > 0);
}

// fungsi penginstallan packages
void install_pkg(const char *pkg_name) {
  char cmd[1024];
  char recipe_path[256];
  Recipe rec;

  system("mkdir -p /tmp/spectre ~/.local/bin ~/.local/share/spectre");

  // unduh recipe dari github
  snprintf(recipe_path, sizeof(recipe_path), "/tmp/spectre/%s.recipe",
           pkg_name);
  snprintf(cmd, sizeof(cmd), "curl -fsSL %s/%s -o %s", REPO_URL, pkg_name,
           recipe_path);

  printf("-> taking and build the recipe '%s' ...\n", pkg_name);
  if (system(cmd) != 0) {
    printf("-> lost: pkg not found.\n");
    return;
  }

  if (!parse_recipe(recipe_path, &rec)) {
    printf("error: recipe has lost his blueprint.\n");
    return;
  }

  // unduh dan ekstrak arsip paket
  printf("-> downloading %s ...\n", rec.url);
  snprintf(cmd, sizeof(cmd),
           "curl -fsSL %s -o /tmp/spectre/pkg.tar && tar -xf "
           "/tmp/spectre/pkg.tar -C /tmp/spectre",
           rec.url);
  if (system(cmd) != 0) {
    printf("error: failed to download or extract package.\n");
    return;
  }

  // pasang ke ~/.local/share/spectre/apps dan buat symlink di ~/.local/bin
  printf("-> installing '%s' ...\n", pkg_name);
  snprintf(
      cmd, sizeof(cmd),
      "mkdir -p ~/.local/share/spectre/apps/%s && "
      "cp -rf /tmp/spectre/$(dirname %s)/* ~/.local/share/spectre/apps/%s/ && "
      "ln -sf ~/.local/share/spectre/apps/%s/$(basename %s) ~/.local/bin/%s",
      pkg_name, rec.bin, pkg_name, pkg_name, rec.bin, pkg_name);
  if (system(cmd) != 0) {
    printf("error: failed to install binary.\n");
    return;
  }

  // catat untuk keperluan remove
  snprintf(cmd, sizeof(cmd), "echo %s > ~/.local/share/spectre/%s.installed",
           pkg_name, pkg_name);
  system(cmd);

  // bersihkan folder sementara
  system("rm -rf /tmp/spectre/*");
  printf("-> done! '%s' has been installed.\n", pkg_name);
}

// fungsi penghapus packages
void remove_pkg(const char *pkg_name) {
  char record_path[256];
  char bin_name[128];
  char cmd[512];

  snprintf(record_path, sizeof(record_path),
           "%s/.local/share/spectre/%s.installed", getenv("HOME"), pkg_name);
  FILE *file = fopen(record_path, "r");
  if (!file) {
    printf("error '%s' package never been here.\n", pkg_name);
    return;
  }

  if (fgets(bin_name, sizeof(bin_name), file)) {
    bin_name[strcspn(bin_name, "/r/n")] = 0;
    snprintf(cmd, sizeof(cmd), "rm -rf ~/.local/bin/%s %s", bin_name,
             record_path);
    system(cmd);
    printf("the '%s' pkg was blew off.\n", pkg_name);
  }

  fclose(file);
}
// call the pkg mngr
int main(int argc, char *argv[]) {
  if (argc < 3) {
    printf("call: \n");
    printf(" %s install <nama_paket>\n", argv[0]);
    printf(" %s remove <nama_paket\n", argv[0]);
    return 1;
  }

  if (strcmp(argv[1], "install") == 0) {
    install_pkg(argv[2]);

  } else if (strcmp(argv[1], "remove") == 0) {
    remove_pkg(argv[2]);
  } else {
    printf("wym its not on the task: %s\n", argv[1]);
    return 1;
  }

  return 0;
}
