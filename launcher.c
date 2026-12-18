#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <iopcontrol.h>
#include <sbv_patches.h>
#include <debug.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define NEUTRINO_ELF "mass:/NEUTRINO/neutrino.elf"
#define GAME_TXT     "mass:/JOGO.TXT"

static void delay_ms(int ms) {
    for (int i = 0; i < ms * 1000; i++) {
        asm("nop");
    }
}

int main(int argc, char *argv[]) {
    SifInitRpc(0);
    init_scr();
    scr_clear();
    scr_printf("Neutrino Launcher - Debug\n");
    scr_printf("-------------------------\n");

    scr_printf("Resetando IOP...\n");
    SifIopReset("", 0);
    while (!SifIopSync()) {}
    SifInitRpc(0);
    sbv_patch_enable_lmb();
    sbv_patch_disable_prefix_check();

    // Tenta carregar drivers USB/BDM do ambiente se estiverem disponiveis em mc0/rom0
    scr_printf("Procurando mass:/JOGO.TXT...\n");

    FILE *f = NULL;
    char iso_path[256] = {0};

    for (int i = 0; i < 40; i++) {
        f = fopen(GAME_TXT, "r");
        if (f != NULL) {
            break;
        }
        if (i % 4 == 0) {
            scr_printf(".");
        }
        delay_ms(250);
    }
    scr_printf("\n");

    if (f == NULL) {
        scr_printf("ERRO: Nao conseguiu abrir %s\n", GAME_TXT);
        scr_printf("Aguardando 8s antes de voltar...\n");
        delay_ms(8000);
        return 0;
    }

    if (fgets(iso_path, sizeof(iso_path), f)) {
        int len = strlen(iso_path);
        while (len > 0 && (iso_path[len-1] == '\n' || iso_path[len-1] == '\r' || iso_path[len-1] == ' ')) {
            iso_path[--len] = '\0';
        }
    }
    fclose(f);

    if (iso_path[0] == '\0') {
        scr_printf("ERRO: JOGO.TXT esta vazio!\n");
        delay_ms(8000);
        return 0;
    }

    scr_printf("OK! Jogo lido:\n%s\n\n", iso_path);
    scr_printf("Chamando %s...\n", NEUTRINO_ELF);
    delay_ms(1500);

    char dvd_arg[270];
    snprintf(dvd_arg, sizeof(dvd_arg), "-dvd=%s", iso_path);

    char *neutrino_argv[3];
    neutrino_argv[0] = NEUTRINO_ELF;
    neutrino_argv[1] = "-bsd=usb";
    neutrino_argv[2] = dvd_arg;

    LoadExecPS2(NEUTRINO_ELF, 3, neutrino_argv);

    // Se chegou aqui, LoadExecPS2 falhou
    scr_printf("ERRO: LoadExecPS2 falhou!\n");
    scr_printf("Verifique se existe %s\n", NEUTRINO_ELF);
    delay_ms(8000);
    return 0;
}
