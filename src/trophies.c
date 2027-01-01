#include "trophies.h"
#include <pspkernel.h>
#include <psprtc.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char* title;
    const char* desc;
} TrophyDef;

static const TrophyDef RE_TROPHIES[TROPHY_GAMES][TROPHY_MAX] = {
    /* Sessao 0: Resident Evil 1 */
    {
        { "Bem-vindo a Raccoon", "Inicie sua jornada na Mansao Spencer." },
        { "Primeiro Sangue", "Sobreviva ao primeiro encontro com um zumbi." },
        { "Mestre das Chaves", "Obtenha a Chave da Armadura." },
        { "Cacador de Cobras", "Derrote Yawn pela primeira vez." },
        { "Planta Carnivora", "Derrote a Planta 42 na casa de hospedes." },
        { "De Volta a Mansao", "Sobreviva aos Hunters ao retornar." },
        { "Laboratorio Subterraneo", "Acesse o laboratorio secreto da Umbrella." },
        { "Arma Suprema", "Derrote o Tyrant T-002 no heliporto." },
        { "Sobrevivente S.T.A.R.S.", "Zere Resident Evil 1 em qualquer modo." },
        { "Sem Salvar", "Termine o jogo sem usar Ink Ribbons." },
        { "Relampago na Mansao", "Zere Resident Evil 1 em menos de 3 horas." },
        { "Arsenal Completo", "Desbloqueie a Rocket Launcher infinita." }
    },
    /* Sessao 1: Resident Evil 2 */
    {
        { "Noite de Pesadelo", "Chegue a delegacia da R.P.D. com vida." },
        { "Delegacia Sitiada", "Encontre a sala segura da R.P.D." },
        { "Mutacao G", "Derrote William Birkin (Estagio 1)." },
        { "Perseguidor Implacavel", "Sobreviva ao primeiro encontro com Mr. X." },
        { "Esgotos de Raccoon", "Alcance os esgotos subterraneos." },
        { "Laboratorio NEST", "Chegue ao complexo subterraneo da Umbrella." },
        { "Pesadelo Final", "Derrote o Super Tyrant." },
        { "Forma Final G", "Derrote William Birkin no trem de fuga." },
        { "Campanha Leon", "Complete a historia de Leon S. Kennedy." },
        { "Campanha Claire", "Complete a historia de Claire Redfield." },
        { "Verdadeiro Final", "Complete os cenarios A e B." },
        { "O Quarto Sobrevivente", "Complete o modo extra do Hunk." }
    },
    /* Sessao 2: Resident Evil 3: Nemesis */
    {
        { "S.T.A.R.S.!", "Sobreviva ao primeiro ataque do Nemesis." },
        { "Ruas em Chamas", "Fuja do centro de Raccoon City." },
        { "O Bonde da Esperanca", "Reative o bonde eletrico da cidade." },
        { "Torre do Relogio", "Chegue a Torre do Relogio Saint Michael." },
        { "Infeccao T-Virus", "Cure Jill com a vacina do hospital." },
        { "Parque de Raccoon", "Atravesse o parque e derrote o Grave Digger." },
        { "Fabrica Abandonada", "Infiltre-se na instalacao de descarte." },
        { "Juizo Final", "Derrote o Nemesis com o Rail Cannon." },
        { "A Ultima Fuga", "Escape de Raccoon City antes da explosao." },
        { "Espirito Mercenario", "Complete o modo The Mercenaries." },
        { "Cacadora de Nemesis", "Derrube o Nemesis em todos os encontros." },
        { "Rank S em Raccoon", "Zere Resident Evil 3 com Rank S." }
    }
};

static const int RE_TROPHY_COUNTS[TROPHY_GAMES] = { 12, 12, 12 };
static TrophyStamp stamps[TROPHY_GAMES][TROPHY_MAX];

void trophies_load(void) {
    memset(stamps, 0, sizeof(stamps));
    SceUID fd = sceIoOpen("trophies.dat", PSP_O_RDONLY, 0777);
    if (fd >= 0) {
        sceIoRead(fd, stamps, sizeof(stamps));
        sceIoClose(fd);
    }
}

int trophies_count(int game) {
    if (game < 0 || game >= TROPHY_GAMES) return 0;
    return RE_TROPHY_COUNTS[game];
}

int trophies_unlocked_count(int game) {
    int n = trophies_count(game), c = 0;
    for (int i = 0; i < n; i++) if (stamps[game][i].unlocked) c++;
    return c;
}

const char* trophies_title(int game, int idx) {
    if (game < 0 || game >= TROPHY_GAMES || idx < 0 || idx >= RE_TROPHY_COUNTS[game]) return "";
    return RE_TROPHIES[game][idx].title;
}

const char* trophies_desc(int game, int idx) {
    if (game < 0 || game >= TROPHY_GAMES || idx < 0 || idx >= RE_TROPHY_COUNTS[game]) return "";
    return RE_TROPHIES[game][idx].desc;
}

const TrophyStamp* trophies_stamp(int game, int idx) {
    if (game < 0 || game >= TROPHY_GAMES || idx < 0 || idx >= RE_TROPHY_COUNTS[game]) return &stamps[0][0];
    return &stamps[game][idx];
}

void trophies_session_start(int game, const uint8_t* wram, size_t wram_size, const uint8_t* rom, size_t rom_size) {
    (void)game; (void)wram; (void)wram_size; (void)rom; (void)rom_size;
}

void trophies_frame(void) {}

void trophies_unlock(int game, int idx) {
    if (game < 0 || game >= TROPHY_GAMES || idx < 0 || idx >= RE_TROPHY_COUNTS[game]) return;
    if (stamps[game][idx].unlocked) return;
    ScePspDateTime tm;
    if (sceRtcGetCurrentClockLocalTime(&tm) >= 0) {
        stamps[game][idx].year   = tm.year;
        stamps[game][idx].month  = tm.month;
        stamps[game][idx].day    = tm.day;
        stamps[game][idx].hour   = tm.hour;
        stamps[game][idx].minute = tm.minute;
        stamps[game][idx].second = tm.second;
    }
    stamps[game][idx].unlocked = 1;
    SceUID fd = sceIoOpen("trophies.dat", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd >= 0) { sceIoWrite(fd, stamps, sizeof(stamps)); sceIoClose(fd); }
}
